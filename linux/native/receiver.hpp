#pragma once
#include "core.hpp"
#include <gio/gio.h>
#include <functional>
#include <memory>

namespace mirror {
enum class Phase { stopped, starting, ready, stopping, failed };
struct Snapshot {
    Phase phase = Phase::stopped;
    std::string pin;
    std::string message = "Récepteur arrêté.";
    std::string diagnostic;
    pid_t pid = 0;
};
struct ReceiverOptions {
    std::string executable = "uxplay";
    unsigned startup_ms = 15000;
    unsigned stop_ms = 2000;
    unsigned probe_delay_ms = 0; // Deterministic stress test of slow socket inspection.
};
class Receiver {
    struct State;
    std::shared_ptr<State> state_;
public:
    explicit Receiver(ReceiverOptions options = {});
    ~Receiver();
    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;
    void on_change(std::function<void(const Snapshot&)> callback);
    bool start(bool audio);
    void stop();
    Snapshot snapshot() const;
};
}
