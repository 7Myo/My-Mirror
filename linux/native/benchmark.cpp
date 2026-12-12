#include "app.hpp"
#include "platform.hpp"
#include <ctime>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <unistd.h>
namespace {
long rss(pid_t pid) {
    std::ifstream status("/proc/" + std::to_string(pid) + "/status");
    std::string key, value;
    while (status >> key) {
        if (key == "VmRSS:") { long size; status >> size; return size; }
        std::getline(status, value);
    }
    return -1;
}
}
int main(int argc, char** argv) {
    auto started = g_get_monotonic_time();
    if (!mirror::initialize_ui(&argc, &argv)) return 1;
    mirror::App app;
    auto deadline = started + 20000000;
    while (app.snapshot().phase != mirror::Phase::ready) {
        while (g_main_context_iteration(nullptr, false)) {}
        if (g_get_monotonic_time() >= deadline || app.snapshot().phase == mirror::Phase::failed) return 1;
        g_usleep(1000);
    }
    double ready_ms = (g_get_monotonic_time() - started) / 1000.0;
    auto cpu = std::clock();
    auto idle_start = g_get_monotonic_time();
    g_timeout_add(3000, +[](gpointer) -> gboolean { gtk_main_quit(); return G_SOURCE_REMOVE; }, nullptr);
    gtk_main();
    double idle_cpu = 100.0 * (std::clock() - cpu) / CLOCKS_PER_SEC / ((g_get_monotonic_time() - idle_start) / 1000000.0);
    std::cout << "{\"implementation\":\"cpp\",\"ready_ms\":" << ready_ms << ",\"rss_kib\":" << rss(getpid())
              << ",\"engine_rss_kib\":" << rss(app.snapshot().pid) << ",\"idle_cpu_percent\":" << idle_cpu << "}\n";
    app.close();
    while (!app.closed()) { g_main_context_iteration(nullptr, true); }
}
