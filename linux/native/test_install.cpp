#include <gio/gio.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <unistd.h>
#include <vector>
namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
std::string run(const std::vector<std::string>& arguments, const std::string& home = {}, const std::string& data = {}) {
    auto* launcher = g_subprocess_launcher_new(static_cast<GSubprocessFlags>(G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE));
    if (!home.empty()) g_subprocess_launcher_setenv(launcher, "HOME", home.c_str(), true);
    if (!data.empty()) g_subprocess_launcher_setenv(launcher, "XDG_DATA_HOME", data.c_str(), true);
    std::vector<const gchar*> argv;
    for (const auto& arg : arguments) argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    GError* error = nullptr;
    auto* process = g_subprocess_launcher_spawnv(launcher, argv.data(), &error);
    g_object_unref(launcher);
    if (!process) { std::string message = error->message; g_clear_error(&error); throw std::runtime_error(message); }
    gchar* output = nullptr;
    bool result = g_subprocess_communicate_utf8(process, nullptr, nullptr, &output, nullptr, &error);
    std::string text = output ? output : "";
    g_free(output);
    result = result && g_subprocess_get_successful(process);
    g_object_unref(process);
    g_clear_error(&error);
    if (!result) throw std::runtime_error(text);
    return text;
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Application path required");
        namespace fs = std::filesystem;
        auto executable = fs::absolute(argv[1]).string();
        char temporary[] = "/tmp/my-mirror-install-XXXXXX";
        require(mkdtemp(temporary), "Temporary prefix");
        auto prefix = fs::path(temporary) / "user's \"quoted\" $cash `tick` %field \\ slash";
        run({executable, "--install", "--prefix", prefix.string()});
        auto installed = prefix / "bin/my-mirror";
        require(run({installed.string(), "--version"}).find("C++/GTK") != std::string::npos, "Installed binary version");
        auto legacy = prefix / "share/my-mirror/my_mirror.py";
        fs::create_directories(legacy.parent_path());
        std::ofstream(legacy) << "obsolete payload";
        auto extra = legacy.parent_path() / "keep-me.txt";
        std::ofstream(extra) << "user data";
        // Reinstall from the running installed executable: replacement must be atomic.
        run({installed.string(), "--install", "--prefix", prefix.string()});
        require(!fs::exists(legacy) && fs::exists(extra), "Legacy migration must preserve user files");
        auto desktop = prefix / "share/applications/io.github.SevenMyo.MyMirror.desktop";
        auto* entry = g_key_file_new();
        require(g_key_file_load_from_file(entry, desktop.c_str(), G_KEY_FILE_NONE, nullptr), "Desktop entry parses");
        auto* exec = g_key_file_get_string(entry, "Desktop Entry", "Exec", nullptr);
        require(exec && std::string(exec).find("%%field") != std::string::npos, "Desktop field codes escaped");
        g_free(exec);
        g_key_file_unref(entry);
        run({installed.string(), "--uninstall", "--prefix", prefix.string()});
        require(!fs::exists(installed) && !fs::exists(desktop), "Uninstall binary and desktop entry");
        require(fs::exists(extra), "Uninstall preserves user files");
        run({executable, "--uninstall", "--prefix", prefix.string()});
        auto home = fs::path(temporary) / "home", data = fs::path(temporary) / "data";
        run({executable, "--install"}, home.string(), data.string());
        require(fs::exists(home / ".local/bin/my-mirror"), "Default user binary");
        require(fs::exists(data / "icons/hicolor/scalable/apps/io.github.SevenMyo.MyMirror.svg"), "XDG data directory");
        run({executable, "--uninstall"}, home.string(), data.string());
        fs::remove_all(temporary);
        std::cout << "Native install: spaces, quotes, field codes, XDG, self-update, legacy migration and safe uninstall OK\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
