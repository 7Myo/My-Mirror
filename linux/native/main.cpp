#include "app.hpp"
#include "platform.hpp"
#include "install.hpp"
#include <cerrno>
#include <cstring>
#include <iostream>
#include <fcntl.h>
#include <sys/file.h>
#include <glib/gstdio.h>
#include <unistd.h>
int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
        std::cout << "My Mirror Linux " MY_MIRROR_VERSION " (C++/GTK)\n";
        return 0;
    }
    if (argc >= 2 && (std::strcmp(argv[1], "--install") == 0 || std::strcmp(argv[1], "--uninstall") == 0)) {
        if (argc != 2 && (argc != 4 || std::strcmp(argv[2], "--prefix") != 0)) {
            std::cerr << "Usage: my-mirror --install|--uninstall [--prefix /chemin]\n";
            return 2;
        }
        try { mirror::install_for_user(std::strcmp(argv[1], "--uninstall") == 0, argc == 4 ? argv[3] : ""); }
        catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
        return 0;
    }
    if (argc > 1) { std::cerr << "Options: --version, --install, --uninstall\n"; return 2; }
    if (!mirror::initialize_ui(&argc, &argv)) {
        std::cerr << "Impossible d’ouvrir My Mirror : démarre-le dans une session graphique Linux (X11 ou Wayland).\n";
        return 1;
    }
    std::string directory = std::string(g_get_user_cache_dir()) + "/my-mirror";
    if (g_mkdir_with_parents(directory.c_str(), 0700) != 0) {
        std::cerr << "Impossible de créer le dossier de verrouillage : " << std::strerror(errno) << '\n';
        return 1;
    }
    int lock = g_open((directory + "/instance.lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB) != 0) {
        auto* dialog = gtk_message_dialog_new(nullptr, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "My Mirror est déjà ouvert ou son verrou est inaccessible.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        if (lock >= 0) close(lock);
        return 1;
    }
    {
        mirror::App app;
        gtk_main();
    }
    close(lock);
}
