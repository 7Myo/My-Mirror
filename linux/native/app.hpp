#pragma once
#include "receiver.hpp"
#include <gtk/gtk.h>

namespace mirror {
class App {
    std::string engine_;
    Receiver receiver_;
    GtkWidget *window_, *status_, *pin_, *audio_, *action_, *details_, *diagnostic_;
    GSubprocess* installer_ = nullptr;
    guint install_timeout_ = 0;
    GtkCssProvider* css_ = nullptr;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    bool closing_ = false, restarting_ = false, preparing_ = false, closed_ = false;
    void update(const Snapshot& snapshot);
    void prepare();
    void run_preparation(bool service);
public:
    explicit App(ReceiverOptions options = {}, bool automatic = true);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;
    void start();
    void set_audio(bool enabled);
    void close();
    bool closed() const { return closed_; }
    Snapshot snapshot() const { return receiver_.snapshot(); }
    GtkWidget* window() const { return window_; }
};
}
