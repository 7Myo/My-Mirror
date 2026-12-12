// A real subprocess fixture; never shipped as the receiver.
#include <arpa/inet.h>
#include <csignal>
#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/socket.h>
int main(int argc, char** argv) {
    std::string mode(argv[0]);
    if (mode.find("ignore") != std::string::npos) signal(SIGTERM, SIG_IGN);
    if (mode.find("crash") != std::string::npos) {
        std::cout << std::string(1000000, 'x') << "final diagnostic\n" << std::flush;
        return 1;
    }
    int fd = socket(AF_INET, SOCK_STREAM, 0), reuse = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(7011);
    if (mode.find("nosocket") == std::string::npos &&
        (bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0 || listen(fd, 1) != 0)) {
        std::cerr << "port busy\n";
        return 2;
    }
    for (int i = 1; i < argc; ++i) std::cout << argv[i] << ' ';
    std::cout << '\n' << std::flush;
    if (mode.find("closedpipe") != std::string::npos) { close(STDOUT_FILENO); close(STDERR_FILENO); }
    for (;;) pause();
}
