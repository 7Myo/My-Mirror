#include "app.hpp"
#include "platform.hpp"
#include <iostream>

namespace {
struct Frame { bool painted = false, timed_out = false; };
bool readable(GdkPixbuf* image) {
    const int width = gdk_pixbuf_get_width(image), height = gdk_pixbuf_get_height(image);
    const int stride = gdk_pixbuf_get_rowstride(image), channels = gdk_pixbuf_get_n_channels(image);
    const auto* pixels = gdk_pixbuf_read_pixels(image);
    unsigned dark = 0, light = 0, count = 0;
    // Ignore the outer border: it alone must not make an empty window pass.
    for (int y = 20; y < height - 20; ++y) {
        for (int x = 20; x < width - 20; ++x) {
            const auto* pixel = pixels + y * stride + x * channels;
            const int brightness = (pixel[0] + pixel[1] + pixel[2]) / 3;
            dark += brightness < 80;
            light += brightness > 200;
            ++count;
        }
    }
    return count && dark > count / 500 && light > count / 2;
}
}
int main(int argc, char** argv) {
    if (!mirror::initialize_ui(&argc, &argv) || argc != 2) return 1;
    mirror::App app({}, false);
    gtk_window_set_focus(GTK_WINDOW(app.window()), nullptr);
    auto* window = gtk_widget_get_window(app.window());
    auto* clock = gdk_window_get_frame_clock(window);
    Frame frame;
    const auto painted = g_signal_connect(clock, "after-paint", G_CALLBACK(+[](GdkFrameClock*, gpointer data) {
        static_cast<Frame*>(data)->painted = true;
    }), &frame);
    const auto timeout = g_timeout_add_seconds(5, +[](gpointer data) -> gboolean {
        static_cast<Frame*>(data)->timed_out = true;
        return G_SOURCE_REMOVE;
    }, &frame);
    gtk_widget_queue_draw(app.window());
    gdk_frame_clock_request_phase(clock, GDK_FRAME_CLOCK_PHASE_AFTER_PAINT);
    while (!frame.painted && !frame.timed_out) g_main_context_iteration(nullptr, true);
    g_signal_handler_disconnect(clock, painted);
    if (!frame.timed_out) g_source_remove(timeout);
    if (!frame.painted) { std::cerr << "GTK did not finish drawing the window\n"; return 1; }
    // Drawing requests must reach the X server before reading its window pixels.
    gdk_display_sync(gdk_window_get_display(window));
    auto* image = gdk_pixbuf_get_from_window(window, 0, 0, gdk_window_get_width(window), gdk_window_get_height(window));
    if (!image) return 1;
    if (!readable(image)) {
        std::cerr << "Refusing to save an empty or black screenshot\n";
        g_object_unref(image);
        return 1;
    }
    GError* error = nullptr;
    bool saved = gdk_pixbuf_save(image, argv[1], "png", &error, nullptr);
    if (error) { std::cerr << error->message << '\n'; g_error_free(error); }
    g_object_unref(image);
    app.close();
    return saved ? 0 : 1;
}
