#include "receiver.hpp"
#include <csignal>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<class Predicate> void until(Predicate predicate, unsigned timeout = 4000) {
    auto deadline = g_get_monotonic_time() + static_cast<gint64>(timeout) * 1000;
    while (!predicate()) {
        while (g_main_context_iteration(nullptr, false)) {}
        if (g_get_monotonic_time() >= deadline) throw std::runtime_error("Async receiver timed out");
        g_usleep(1000);
    }
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Fixture executable required");
        namespace fs = std::filesystem;
        auto executable = fs::absolute(argv[1]);
        char temporary[] = "/tmp/my mirror receiver-XXXXXX";
        require(mkdtemp(temporary), "Temporary fixture directory");
        auto fixture = [&](const char* name) {
            auto path = fs::path(temporary) / name;
            fs::create_symlink(executable, path);
            return path.string();
        };
        mirror::Receiver missing({"/nonexistent/my-mirror/uxplay"});
        require(!missing.start(true), "Missing executable must fail");
        require(missing.snapshot().phase == mirror::Phase::failed && missing.snapshot().pin.empty(), "Failed start state");

        mirror::Receiver receiver({fixture("normal"), 3000, 100});
        require(receiver.start(true), "Start");
        require(!receiver.start(true), "Duplicate start rejected");
        until([&] { return receiver.snapshot().phase == mirror::Phase::ready; });
        auto old_pid = receiver.snapshot().pid;
        auto started = g_get_monotonic_time();
        receiver.stop();
        require(g_get_monotonic_time() - started < 100000, "Stop blocked caller");
        receiver.stop(); // Must be idempotent while asynchronous stop is pending.
        require(!receiver.start(false), "Restart cannot overlap stop");
        until([&] { return receiver.snapshot().phase == mirror::Phase::stopped; });
        require(kill(old_pid, 0) < 0 && errno == ESRCH, "Process reaped");
        require(receiver.start(false), "Restart muted");
        until([&] { return receiver.snapshot().phase == mirror::Phase::ready; });
        receiver.stop();
        until([&] { return receiver.snapshot().phase == mirror::Phase::stopped; });
        require(receiver.snapshot().diagnostic.find("-as 0") != std::string::npos, "Audio restart arguments");

        mirror::Receiver crash({fixture("crash"), 3000, 100});
        require(crash.start(true), "Crash fixture start");
        until([&] { return crash.snapshot().phase == mirror::Phase::failed; });
        require(crash.snapshot().diagnostic.size() <= mirror::log_limit, "Logs must stay bounded");
        require(crash.snapshot().diagnostic.find("final diagnostic") != std::string::npos, "Final crash output");
        require(crash.snapshot().pin.empty(), "Crash clears PIN");

        mirror::Receiver closed_pipe({fixture("closedpipe"), 3000, 100});
        require(closed_pipe.start(true), "Closed output pipe start");
        until([&] { return closed_pipe.snapshot().phase == mirror::Phase::ready; });
        closed_pipe.stop();
        until([&] { return closed_pipe.snapshot().phase == mirror::Phase::stopped; });

        mirror::Receiver timeout({fixture("nosocket"), 200, 100});
        require(timeout.start(true), "Timeout fixture start");
        until([&] { return timeout.snapshot().phase == mirror::Phase::failed; });
        require(timeout.snapshot().message.find("Aucun port") != std::string::npos, "Readiness timeout diagnostic");

        mirror::Receiver stubborn({fixture("ignore"), 3000, 150, 350});
        require(stubborn.start(true), "Stubborn fixture start");
        unsigned beats = 0;
        auto heartbeat = g_timeout_add(10, +[](gpointer data) -> gboolean {
            ++*static_cast<unsigned*>(data);
            return G_SOURCE_CONTINUE;
        }, &beats);
        until([&] { return stubborn.snapshot().phase == mirror::Phase::ready; });
        require(beats > 20, "Slow socket inspection blocked GLib events");
        beats = 0;
        old_pid = stubborn.snapshot().pid;
        stubborn.stop();
        until([&] { return stubborn.snapshot().phase == mirror::Phase::stopped; });
        g_source_remove(heartbeat);
        require(beats >= 8, "Forced stop blocked GLib events");
        require(kill(old_pid, 0) < 0 && errno == ESRCH, "Forced process reaped");

        // Cancel a probe then immediately start a fresh generation.
        require(receiver.start(true), "Start before cancellation");
        receiver.stop();
        until([&] { return receiver.snapshot().phase == mirror::Phase::stopped; });
        require(receiver.start(true), "Start after cancelled probe");
        until([&] { return receiver.snapshot().phase == mirror::Phase::ready; });
        receiver.stop();
        until([&] { return receiver.snapshot().phase == mirror::Phase::stopped; });
        fs::remove_all(temporary);
        std::cout << "Native receiver: startup, restart, crash, bounded logs, timeout, cancellation, forced stop and event delivery OK\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
