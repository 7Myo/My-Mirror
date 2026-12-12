#include "app.hpp"
#include "platform.hpp"
#include <iostream>
int main(int argc, char** argv) {
    if (!mirror::initialize_ui(&argc, &argv) || argc != 2) return 1;
    mirror::App app({}, false);
    gtk_window_set_focus(GTK_WINDOW(app.window()), nullptr);
    while (g_main_context_iteration(nullptr, false)) {}
    auto* window = gtk_widget_get_window(app.window());
    auto* image = gdk_pixbuf_get_from_window(window, 0, 0, gdk_window_get_width(window), gdk_window_get_height(window));
    if (!image) return 1;
    GError* error = nullptr;
    bool saved = gdk_pixbuf_save(image, argv[1], "png", &error, nullptr);
    if (error) { std::cerr << error->message << '\n'; g_error_free(error); }
    g_object_unref(image);
    app.close();
    return saved ? 0 : 1;
}
