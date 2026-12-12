#include "install.hpp"
#include <gio/gio.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

namespace mirror {
namespace {
constexpr const char* app_id = "io.github.SevenMyo.MyMirror";
std::string desktop_value(const std::string& value, bool command) {
    std::string escaped;
    for (char c : value) {
        if (c == '\n' || c == '\r') throw std::runtime_error("Le chemin d’installation contient un retour à la ligne.");
        if (command && c == '%') { escaped += "%%"; continue; }
        if (command && (c == '"' || c == '`' || c == '$')) escaped += "\\\\";
        if (c == '\\') escaped += command ? "\\\\\\" : "\\";
        escaped += c;
    }
    return command ? '"' + escaped + '"' : escaped;
}
void write_file(const std::filesystem::path& path, const char* bytes, gsize size, int mode) {
    std::filesystem::create_directories(path.parent_path());
    GError* error = nullptr;
    if (!g_file_set_contents_full(path.c_str(), bytes, static_cast<gssize>(size),
            G_FILE_SET_CONTENTS_CONSISTENT, mode, &error)) {
        std::string message = error->message;
        g_clear_error(&error);
        throw std::runtime_error(message);
    }
    std::filesystem::permissions(path, static_cast<std::filesystem::perms>(mode));
}
}
void install_for_user(bool uninstall, const std::filesystem::path& requested_prefix) {
    namespace fs = std::filesystem;
    const auto prefix = requested_prefix.empty() ? fs::path(g_get_home_dir()) / ".local" : fs::absolute(requested_prefix).lexically_normal();
    const auto data = requested_prefix.empty() ? fs::path(g_get_user_data_dir()) : prefix / "share";
    const auto binary = prefix / "bin/my-mirror";
    const auto desktop = data / (std::string("applications/") + app_id + ".desktop");
    const auto icon = data / (std::string("icons/hicolor/scalable/apps/") + app_id + ".svg");
    // Validate before writing or deleting anything.
    const auto command = desktop_value(binary.string(), true);
    const auto icon_value = desktop_value(icon.string(), false);
    if (uninstall) {
        for (const auto& path : {binary, desktop, icon, data / "my-mirror/my_mirror.py"}) fs::remove(path);
        std::error_code ignored;
        fs::remove(data / "my-mirror", ignored); // Never remove user-added files recursively.
        std::cout << "My Mirror désinstallé. Les autres applications et dépendances sont conservées.\n";
        return;
    }
    GError* error = nullptr;
    gsize size = 0;
    gchar* contents = nullptr;
    if (!g_file_get_contents("/proc/self/exe", &contents, &size, &error)) {
        std::string message = error->message;
        g_clear_error(&error);
        throw std::runtime_error(message);
    }
    try { write_file(binary, contents, size, 0755); }
    catch (...) { g_free(contents); throw; }
    g_free(contents);
    auto* bytes = g_resources_lookup_data("/io/github/SevenMyo/MyMirror/app-icon.svg", G_RESOURCE_LOOKUP_FLAGS_NONE, &error);
    if (!bytes) {
        std::string message = error->message;
        g_clear_error(&error);
        throw std::runtime_error(message);
    }
    const auto* svg = static_cast<const char*>(g_bytes_get_data(bytes, &size));
    try { write_file(icon, svg, size, 0644); }
    catch (...) { g_bytes_unref(bytes); throw; }
    g_bytes_unref(bytes);
    std::string entry = "[Desktop Entry]\nType=Application\nName=My Mirror\nComment=Recevoir la recopie AirPlay sur le réseau local\nExec=/usr/bin/env " + command +
        "\nIcon=" + icon_value + "\nTerminal=false\nCategories=AudioVideo;Network;\nStartupNotify=false\n";
    write_file(desktop, entry.data(), entry.size(), 0644);
    // Remove the obsolete Python payload when upgrading the former native installation.
    fs::remove(data / "my-mirror/my_mirror.py");
    std::cout << "My Mirror installé : " << binary << "\n";
}
}
