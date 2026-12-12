#include "app.hpp"
#include "platform.hpp"
#include <algorithm>
#include <csignal>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
template<class Predicate> void until(Predicate predicate, unsigned timeout = 5000) {
    auto deadline = g_get_monotonic_time() + static_cast<gint64>(timeout) * 1000;
    while (!predicate()) {
        while (g_main_context_iteration(nullptr, false)) {}
        if (g_get_monotonic_time() >= deadline) throw std::runtime_error("GUI operation timed out");
        g_usleep(1000);
    }
}
struct Heartbeats { unsigned count = 0; gint64 last = 0, max_gap = 0; };
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Fixture path or --real required");
        require(mirror::initialize_ui(&argc, &argv), "GTK display required");
        bool real = std::string(argv[1]) == "--real";
        char temporary[] = "/tmp/my-mirror-gui-XXXXXX";
        require(mkdtemp(temporary), "Temporary fixture directory");
        std::string executable = "uxplay";
        if (!real) {
            auto path = std::filesystem::path(temporary) / "ignore";
            std::filesystem::create_symlink(std::filesystem::absolute(argv[1]), path);
            executable = path.string();
        }
        mirror::App app({executable, 15000, real ? 2000u : 200u, real ? 0u : 350u});
        Heartbeats beats;
        auto source = g_timeout_add(20, +[](gpointer data) -> gboolean {
            auto* beats = static_cast<Heartbeats*>(data);
            auto now = g_get_monotonic_time();
            if (beats->last) beats->max_gap = std::max(beats->max_gap, now - beats->last);
            beats->last = now;
            ++beats->count;
            return G_SOURCE_CONTINUE;
        }, &beats);
        until([&] { return app.snapshot().phase == mirror::Phase::ready; }, 20000);
        require(gtk_widget_get_mapped(app.window()), "Window visible");
        require(app.snapshot().pin.size() == 4, "PIN displayed");
        auto old_pid = app.snapshot().pid;
        app.set_audio(false);
        until([&] { return app.snapshot().phase == mirror::Phase::ready && app.snapshot().pid != old_pid; }, 20000);
        require(kill(old_pid, 0) < 0 && errno == ESRCH, "Old receiver reaped before restart");
        old_pid = app.snapshot().pid;
        kill(old_pid, SIGKILL);
        until([&] { return app.snapshot().phase == mirror::Phase::failed; });
        require(app.snapshot().pin.empty(), "Crash clears PIN");
        app.start();
        until([&] { return app.snapshot().phase == mirror::Phase::ready; }, 20000);
        // Request a close while an audio restart is still stopping the child.
        old_pid = app.snapshot().pid;
        app.set_audio(true);
        auto before = g_get_monotonic_time();
        app.close();
        require(g_get_monotonic_time() - before < 100000, "Close blocked GTK");
        until([&] { return app.closed(); });
        g_source_remove(source);
        require(app.snapshot().pid == 0, "Close must not restart pending audio");
        require(kill(old_pid, 0) < 0 && errno == ESRCH, "Closed receiver reaped");
        require(beats.count > 5, "GTK events were not delivered");
        require(beats.max_gap < 250000, "GTK events stalled for more than 250 ms");
        std::cout << (real ? "Real UxPlay" : "Stress fixture") << ": GTK startup, audio restart, crash/retry, close during restart OK; "
                  << beats.count << " events, max gap " << beats.max_gap / 1000.0 << " ms\n";
        std::filesystem::remove_all(temporary);
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
