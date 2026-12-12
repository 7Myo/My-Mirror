#pragma once
#include <gtk/gtk.h>
namespace mirror {
inline bool initialize_ui(int* argc, char*** argv) {
    // The control window has no GL content. Avoid loading a GPU driver/LLVM
    // just to initialize GTK. Respect an explicit user choice and restore the
    // environment before spawning UxPlay so video acceleration is unaffected.
    bool default_gl = g_getenv("GDK_GL") == nullptr;
    if (default_gl) g_setenv("GDK_GL", "disable", true);
    bool initialized = gtk_init_check(argc, argv);
    if (default_gl) g_unsetenv("GDK_GL");
    return initialized;
}
}
