#include "app.hpp"
#include <utility>
#include <vector>

namespace mirror {
namespace {
GtkWidget* label(const char* text, const char* name = nullptr) {
    auto* widget = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(widget), 0);
    gtk_label_set_line_wrap(GTK_LABEL(widget), true);
    gtk_label_set_line_wrap_mode(GTK_LABEL(widget), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_max_width_chars(GTK_LABEL(widget), 42);
    if (name) gtk_widget_set_name(widget, name);
    return widget;
}
void show_image(GtkWidget* box, const char* resource, int size) {
    GError* error = nullptr;
    auto* pixbuf = gdk_pixbuf_new_from_resource_at_scale(resource, size, size, true, &error);
    if (pixbuf) {
        gtk_box_pack_start(GTK_BOX(box), gtk_image_new_from_pixbuf(pixbuf), false, false, 0);
        g_object_unref(pixbuf);
    }
    g_clear_error(&error);
}
bool available(const char* program) {
    auto* path = g_find_program_in_path(program);
    bool found = path != nullptr;
    g_free(path);
    return found;
}
}
App::App(ReceiverOptions options, bool automatic) : engine_(options.executable), receiver_(std::move(options)) {
    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    g_object_ref_sink(window_);
    gtk_window_set_title(GTK_WINDOW(window_), "My Mirror");
    gtk_window_set_resizable(GTK_WINDOW(window_), false);
    gtk_window_set_position(GTK_WINDOW(window_), GTK_WIN_POS_CENTER);
    gtk_window_set_icon_name(GTK_WINDOW(window_), "io.github.SevenMyo.MyMirror");
    auto* icon = gdk_pixbuf_new_from_resource_at_scale("/io/github/SevenMyo/MyMirror/app-icon.png", 64, 64, true, nullptr);
    if (icon) { gtk_window_set_icon(GTK_WINDOW(window_), icon); g_object_unref(icon); }
    auto* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 24);
    gtk_container_add(GTK_CONTAINER(window_), box);
    auto* header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    show_image(header, "/io/github/SevenMyo/MyMirror/logo.png", 54);
    auto* titles = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_pack_start(GTK_BOX(titles), label("My Mirror", "title"), false, false, 0);
    status_ = label("Récepteur arrêté.", "status");
    gtk_widget_set_size_request(status_, 270, -1);
    gtk_box_pack_start(GTK_BOX(titles), status_, false, false, 0);
    gtk_box_pack_start(GTK_BOX(header), titles, true, true, 0);
    gtk_box_pack_start(GTK_BOX(box), header, false, false, 0);
    gtk_box_pack_start(GTK_BOX(box), label("My-Mirror", "receiver-name"), false, false, 0);
    auto* code_label = gtk_label_new_with_mnemonic("_Code AirPlay");
    gtk_label_set_xalign(GTK_LABEL(code_label), 0);
    gtk_box_pack_start(GTK_BOX(box), code_label, false, false, 0);
    pin_ = gtk_entry_new();
    gtk_widget_set_name(pin_, "pin");
    gtk_editable_set_editable(GTK_EDITABLE(pin_), false);
    gtk_entry_set_alignment(GTK_ENTRY(pin_), 0.5);
    gtk_entry_set_width_chars(GTK_ENTRY(pin_), 12);
    gtk_entry_set_text(GTK_ENTRY(pin_), "—");
    gtk_label_set_mnemonic_widget(GTK_LABEL(code_label), pin_);
    gtk_box_pack_start(GTK_BOX(box), pin_, false, false, 0);
    audio_ = gtk_check_button_new_with_mnemonic("_Son AirPlay");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(audio_), true);
    gtk_box_pack_start(GTK_BOX(box), audio_, false, false, 0);
    gtk_box_pack_start(GTK_BOX(box), label("Sur l’iPhone, ouvre Recopie de l’écran puis choisis My-Mirror."), false, false, 0);
    action_ = gtk_button_new_with_mnemonic("_Réessayer");
    gtk_widget_set_halign(action_, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), action_, false, false, 0);
    details_ = gtk_expander_new("Détails du moteur");
    diagnostic_ = label("");
    gtk_label_set_selectable(GTK_LABEL(diagnostic_), true);
    auto* scroll = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll, -1, 120);
    gtk_container_add(GTK_CONTAINER(scroll), diagnostic_);
    gtk_container_add(GTK_CONTAINER(details_), scroll);
    gtk_box_pack_start(GTK_BOX(box), details_, false, false, 0);
    gtk_box_pack_start(GTK_BOX(box), label("Created by 7myo", "credit"), false, false, 0);
    // Respect desktop high-contrast themes; only apply the familiar palette otherwise.
    gchar* theme = nullptr;
    g_object_get(gtk_settings_get_default(), "gtk-theme-name", &theme, nullptr);
    css_ = gtk_css_provider_new();
    std::string rules = "#title { font-size: 30px; font-weight: bold; } #receiver-name { font-size: 18px; font-weight: bold; } #pin { font-size: 42px; font-weight: bold; padding: 6px; }";
    if (!theme || !g_strrstr(theme, "HighContrast"))
        rules += "window { background: white; color: #1a1c1f; } #pin { background: #e7f0fe; color: #1a1c1f; } #status, #credit { color: #525860; }";
    g_free(theme);
    gtk_css_provider_load_from_data(css_, rules.c_str(), -1, nullptr);
    gtk_style_context_add_provider_for_screen(gtk_widget_get_screen(window_), GTK_STYLE_PROVIDER(css_), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_signal_connect(window_, "delete-event", G_CALLBACK(+[](GtkWidget*, GdkEvent*, gpointer data) -> gboolean {
        static_cast<App*>(data)->close();
        return true;
    }), this);
    g_signal_connect(window_, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer data) {
        auto* app = static_cast<App*>(data);
        app->closed_ = true;
        if (gtk_main_level()) gtk_main_quit();
    }), this);
    g_signal_connect(action_, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        auto* app = static_cast<App*>(data);
        if (g_object_get_data(G_OBJECT(app->action_), "setup")) app->prepare();
        else app->start();
    }), this);
    g_signal_connect(audio_, "toggled", G_CALLBACK(+[](GtkToggleButton*, gpointer data) {
        auto* app = static_cast<App*>(data);
        if (app->preparing_ || app->closing_) return;
        auto state = app->receiver_.snapshot();
        if (state.pid) { app->restarting_ = true; app->receiver_.stop(); }
    }), this);
    receiver_.on_change([this](const Snapshot& snapshot) { update(snapshot); });
    gtk_widget_show_all(window_);
    gtk_widget_hide(details_);
    if (automatic) start();
}
App::~App() {
    *alive_ = false;
    if (install_timeout_) g_source_remove(install_timeout_);
    gtk_style_context_remove_provider_for_screen(gtk_widget_get_screen(window_), GTK_STYLE_PROVIDER(css_));
    g_object_unref(css_);
    receiver_.on_change({});
    if (installer_) { g_subprocess_force_exit(installer_); g_object_unref(installer_); }
    if (!closed_) gtk_widget_destroy(window_);
    g_object_unref(window_);
}
void App::update(const Snapshot& snapshot) {
    gtk_label_set_text(GTK_LABEL(status_), snapshot.message.c_str());
    gtk_entry_set_text(GTK_ENTRY(pin_), snapshot.pin.empty() ? "—" : snapshot.pin.c_str());
    bool active = snapshot.phase == Phase::starting || snapshot.phase == Phase::ready || snapshot.phase == Phase::stopping;
    gtk_widget_set_sensitive(audio_, !closing_ && !preparing_ && snapshot.phase != Phase::stopping);
    gtk_widget_set_visible(action_, !active && !closing_);
    gtk_label_set_text(GTK_LABEL(diagnostic_), snapshot.diagnostic.c_str());
    gtk_widget_set_visible(details_, snapshot.phase == Phase::failed && !snapshot.diagnostic.empty());
    if (!snapshot.pid) {
        if (closing_) gtk_widget_destroy(window_);
        else if (restarting_) { restarting_ = false; start(); }
    }
}
void App::start() {
    if (preparing_ || closing_ || receiver_.snapshot().pid) return;
    if (!available(engine_.c_str())) {
        gtk_label_set_text(GTK_LABEL(status_), "Une préparation AirPlay est nécessaire.");
        gtk_button_set_label(GTK_BUTTON(action_), "_Préparer AirPlay");
        g_object_set_data(G_OBJECT(action_), "setup", GINT_TO_POINTER(1));
        gtk_widget_show(action_);
        return;
    }
    g_object_set_data(G_OBJECT(action_), "setup", nullptr);
    gtk_button_set_label(GTK_BUTTON(action_), "_Réessayer");
    receiver_.start(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(audio_)));
}
void App::set_audio(bool enabled) { gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(audio_), enabled); }
void App::close() {
    if (preparing_) return;
    closing_ = true;
    restarting_ = false;
    if (receiver_.snapshot().pid) receiver_.stop();
    else gtk_widget_destroy(window_);
}
void App::prepare() {
    if (preparing_ || closing_) return;
    if (!available("apt-get") || !available("pkexec")) {
        gtk_label_set_text(GTK_LABEL(status_), "Installe UxPlay et Avahi avec ta distribution, ou réinstalle le Flatpak. Consulte le guide Linux.");
        return;
    }
    auto* dialog = gtk_message_dialog_new(GTK_WINDOW(window_), GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_QUESTION, GTK_BUTTONS_OK_CANCEL,
        "Installer UxPlay, Avahi et les composants vidéo ? Linux demandera une autorisation administrateur.");
    int answer = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    if (answer != GTK_RESPONSE_OK) return;
    run_preparation(false);
}
void App::run_preparation(bool service) {
    const gchar* packages[] = {"pkexec", "apt-get", "install", "-y", "uxplay", "avahi-daemon",
        "gstreamer1.0-plugins-base", "gstreamer1.0-plugins-good", "gstreamer1.0-plugins-bad",
        "gstreamer1.0-libav", "gstreamer1.0-gl", nullptr};
    const gchar* start_service[] = {"pkexec", "systemctl", "start", "avahi-daemon", nullptr};
    GError* error = nullptr;
    installer_ = g_subprocess_newv(service ? start_service : packages, static_cast<GSubprocessFlags>(G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE), &error);
    if (!installer_) {
        gtk_label_set_text(GTK_LABEL(status_), error->message);
        g_clear_error(&error);
        return;
    }
    preparing_ = true;
    gtk_widget_set_sensitive(action_, false);
    gtk_widget_set_sensitive(audio_, false);
    gtk_label_set_text(GTK_LABEL(status_), service ? "Démarrage du service Avahi…" : "Installation des composants AirPlay…");
    install_timeout_ = g_timeout_add_seconds(service ? 30 : 900, +[](gpointer data) -> gboolean {
        auto* app = static_cast<App*>(data);
        app->install_timeout_ = 0;
        if (app->installer_) g_subprocess_force_exit(app->installer_);
        return G_SOURCE_REMOVE;
    }, this);
    struct Context { App* app; std::shared_ptr<bool> alive; bool service; };
    g_subprocess_wait_async(installer_, nullptr, +[](GObject* source, GAsyncResult* result, gpointer data) {
        auto context = std::unique_ptr<Context>(static_cast<Context*>(data));
        if (!*context->alive) return;
        auto* app = context->app;
        if (app->install_timeout_) { g_source_remove(app->install_timeout_); app->install_timeout_ = 0; }
        GError* error = nullptr;
        bool done = g_subprocess_wait_finish(G_SUBPROCESS(source), result, &error);
        bool success = done && g_subprocess_get_successful(G_SUBPROCESS(source));
        g_clear_error(&error);
        g_clear_object(&app->installer_);
        app->preparing_ = false;
        gtk_widget_set_sensitive(app->action_, true);
        gtk_widget_set_sensitive(app->audio_, true);
        if (success && !context->service) app->run_preparation(true);
        else if (success) app->start();
        else gtk_label_set_text(GTK_LABEL(app->status_), "Installation annulée ou impossible. Vérifie les dépôts de paquets.");
    }, new Context{this, alive_, service});
}
}
