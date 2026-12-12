#include "receiver.hpp"
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <unistd.h>

namespace mirror {
namespace {
void remove_source(guint& id) {
    if (id) { g_source_remove(id); id = 0; }
}
std::string utf8(const std::string& bytes) {
    auto* text = g_utf8_make_valid(bytes.data(), static_cast<gssize>(bytes.size()));
    std::string result(text);
    g_free(text);
    return result;
}
}
struct Receiver::State {
    ReceiverOptions options;
    Snapshot view;
    std::function<void(const Snapshot&)> changed;
    GSubprocess* process = nullptr;
    GCancellable* probe = nullptr;
    guint log_source = 0, kill_source = 0;
    unsigned generation = 0;
    LogTail log;
    bool requested_stop = false, timed_out = false;
    explicit State(ReceiverOptions value) : options(std::move(value)) {}
    ~State() {
        remove_source(log_source);
        remove_source(kill_source);
        g_clear_object(&probe);
        g_clear_object(&process);
    }
    void notify() { if (changed) changed(view); }
    void cancel_probe() {
        if (probe) g_cancellable_cancel(probe);
        g_clear_object(&probe);
    }
    void signal_group(int signal) {
        if (view.pid > 0) kill(-view.pid, signal);
    }
    bool drain() {
        if (!process) return false;
        auto* stream = G_POLLABLE_INPUT_STREAM(g_subprocess_get_stdout_pipe(process));
        char buffer[4096];
        // Limit work per dispatch even when the child continuously floods stdout.
        for (int i = 0; i < 16; ++i) {
            GError* error = nullptr;
            auto size = g_pollable_input_stream_read_nonblocking(stream, buffer, sizeof buffer, nullptr, &error);
            if (size > 0) log.append(buffer, static_cast<std::size_t>(size));
            if (error) g_error_free(error);
            if (size == 0) return false;
            if (size < 0) break;
        }
        return true;
    }
    using Ref = std::shared_ptr<State>;
    static void destroy_ref(gpointer data) { delete static_cast<Ref*>(data); }
    void watch_logs(const Ref& self) {
        auto* source = g_pollable_input_stream_create_source(
            G_POLLABLE_INPUT_STREAM(g_subprocess_get_stdout_pipe(process)), nullptr);
        g_source_set_callback(source, G_SOURCE_FUNC(+[](GObject*, gpointer data) -> gboolean {
            auto self = *static_cast<Ref*>(data);
            if (self->drain()) return G_SOURCE_CONTINUE;
            self->log_source = 0;
            return G_SOURCE_REMOVE;
        }), new Ref(self), destroy_ref);
        log_source = g_source_attach(source, nullptr);
        g_source_unref(source);
    }
    void begin_stop(const Ref& self) {
        if (!process || requested_stop) return;
        requested_stop = true;
        cancel_probe();
        view.phase = Phase::stopping;
        view.pin.clear();
        view.message = "Arrêt du récepteur…";
        signal_group(SIGTERM);
        kill_source = g_timeout_add_full(G_PRIORITY_DEFAULT, options.stop_ms,
            +[](gpointer data) -> gboolean {
                auto self = *static_cast<Ref*>(data);
                self->kill_source = 0;
                self->signal_group(SIGKILL);
                return G_SOURCE_REMOVE;
            }, new Ref(self), destroy_ref);
        notify();
    }
    struct Probe {
        pid_t pid;
        unsigned generation, timeout, delay;
    };
    void watch_readiness(const Ref& self) {
        probe = g_cancellable_new();
        auto* task = g_task_new(nullptr, probe, +[](GObject*, GAsyncResult* result, gpointer data) {
            auto self = *static_cast<Ref*>(data);
            auto* task = G_TASK(result);
            auto* probe = static_cast<Probe*>(g_task_get_task_data(task));
            GError* error = nullptr;
            bool ready = g_task_propagate_boolean(task, &error);
            bool cancelled = error != nullptr;
            g_clear_error(&error);
            if (probe->generation == self->generation && self->process && !self->requested_stop) {
                if (ready) {
                    self->view.phase = Phase::ready;
                    self->view.message = "Prêt à se connecter";
                    self->cancel_probe();
                    self->notify();
                } else if (!cancelled) {
                    self->timed_out = true;
                    self->begin_stop(self);
                }
            }
            delete static_cast<Ref*>(data);
        }, new Ref(self));
        g_task_set_task_data(task, new Probe{view.pid, generation, options.startup_ms, options.probe_delay_ms},
                            +[](gpointer value) { delete static_cast<Probe*>(value); });
        g_task_run_in_thread(task, +[](GTask* task, gpointer, gpointer data, GCancellable* cancelled) {
            const auto* probe = static_cast<Probe*>(data);
            auto deadline = g_get_monotonic_time() + static_cast<gint64>(probe->timeout) * 1000;
            while (!g_cancellable_is_cancelled(cancelled) && g_get_monotonic_time() < deadline) {
                // Sleep in short slices so cancellation doesn't wait for a slow test probe.
                unsigned remaining = probe->delay;
                while (remaining && !g_cancellable_is_cancelled(cancelled)) {
                    auto slice = std::min(remaining, 20u);
                    g_usleep(slice * 1000);
                    remaining -= slice;
                }
                if (g_cancellable_is_cancelled(cancelled)) break;
                if (receiver_listening(probe->pid)) { g_task_return_boolean(task, true); return; }
                g_usleep(100000);
            }
            if (!g_task_return_error_if_cancelled(task)) g_task_return_boolean(task, false);
        });
        g_object_unref(task);
    }
};

Receiver::Receiver(ReceiverOptions options) : state_(std::make_shared<State>(std::move(options))) {}
Receiver::~Receiver() {
    auto self = state_;
    self->changed = {};
    self->cancel_probe();
    remove_source(self->kill_source);
    // Normal window closure waits asynchronously before destroying Receiver.
    // This is the fallback for an exceptional application shutdown.
    if (self->process) self->signal_group(SIGKILL);
}
void Receiver::on_change(std::function<void(const Snapshot&)> callback) { state_->changed = std::move(callback); }
Snapshot Receiver::snapshot() const { return state_->view; }
bool Receiver::start(bool audio) {
    auto self = state_;
    if (self->process) return false;
    try {
        self->log = LogTail{};
        self->requested_stop = self->timed_out = false;
        self->view = Snapshot{};
        self->view.pin = make_pin();
        auto args = engine_arguments(self->options.executable, self->view.pin, audio);
        std::vector<const gchar*> argv;
        for (const auto& arg : args) argv.push_back(arg.c_str());
        argv.push_back(nullptr);
        auto* launcher = g_subprocess_launcher_new(static_cast<GSubprocessFlags>(
            G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE));
        g_subprocess_launcher_set_child_setup(launcher, +[](gpointer) {
            if (setsid() < 0) _exit(126);
        }, nullptr, nullptr);
        GError* error = nullptr;
        self->process = g_subprocess_launcher_spawnv(launcher, argv.data(), &error);
        g_object_unref(launcher);
        if (!self->process) {
            std::string message = error ? error->message : "Impossible de lancer UxPlay.";
            g_clear_error(&error);
            throw std::runtime_error(message);
        }
        ++self->generation;
        self->view.pid = static_cast<pid_t>(std::strtol(g_subprocess_get_identifier(self->process), nullptr, 10));
        self->view.phase = Phase::starting;
        self->view.message = "Démarrage du récepteur…";
        self->watch_logs(self);
        self->watch_readiness(self);
        g_subprocess_wait_async(self->process, nullptr, +[](GObject* source, GAsyncResult* result, gpointer data) {
            auto self = *static_cast<State::Ref*>(data);
            GError* error = nullptr;
            g_subprocess_wait_finish(G_SUBPROCESS(source), result, &error);
            g_clear_error(&error);
            self->cancel_probe();
            remove_source(self->kill_source);
            self->drain();
            remove_source(self->log_source);
            if (self->requested_stop) self->signal_group(SIGKILL);
            g_clear_object(&self->process);
            self->view.pid = 0;
            self->view.pin.clear();
            self->view.diagnostic = utf8(self->log.bytes());
            self->view.phase = self->requested_stop && !self->timed_out ? Phase::stopped : Phase::failed;
            self->view.message = self->timed_out
                ? "Aucun port AirPlay ne répond. Vérifie Avahi puis réessaie."
                : self->requested_stop ? "Récepteur arrêté."
                : "Le moteur AirPlay s’est arrêté. Vérifie Avahi et les autres récepteurs.";
            self->notify();
            delete static_cast<State::Ref*>(data);
        }, new State::Ref(self));
        self->notify();
        return true;
    } catch (const std::exception& error) {
        self->view.phase = Phase::failed;
        self->view.pin.clear();
        self->view.message = error.what();
        self->notify();
        return false;
    }
}
void Receiver::stop() { state_->begin_stop(state_); }
}
