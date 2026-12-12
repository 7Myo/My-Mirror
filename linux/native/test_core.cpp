#include "core.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
int main() {
    try {
        std::set<std::string> pins;
        for (int i = 0; i < 1000; ++i) {
            auto pin = mirror::make_pin();
            require(pin.size() == 4 && std::stoi(pin) >= 1000 && std::stoi(pin) <= 9999, "PIN range");
            pins.insert(pin);
        }
        require(pins.size() > 500, "PIN generation repeats excessively");
        auto audio = mirror::engine_arguments("/path with spaces/uxplay", "1234", true);
        require(audio.front() == "/path with spaces/uxplay", "Executable must remain one argument");
        require(std::find(audio.begin(), audio.end(), "-as") == audio.end(), "Audio enabled");
        auto muted = mirror::engine_arguments("uxplay", "1234", false);
        require(muted[muted.size()-2] == "-as" && muted.back() == "0", "Audio disabled");
        mirror::LogTail tail;
        std::string noise(1000000, 'x');
        tail.append(noise.data(), noise.size());
        tail.append("final diagnostic", 16);
        require(tail.bytes().size() == mirror::log_limit, "Bounded log");
        require(tail.bytes().substr(tail.bytes().size()-16) == "final diagnostic", "Final diagnostic retained");

        namespace fs = std::filesystem;
        char directory[] = "/tmp/my-mirror-core-XXXXXX";
        require(mkdtemp(directory), "Temporary proc fixture");
        auto base = fs::path(directory) / "42";
        fs::create_directories(base / "fd");
        fs::create_directories(base / "net");
        fs::create_symlink("socket:[123]", base / "fd/3");
        // Missing IPv4 table must not prevent IPv6 detection.
        std::ofstream(base / "net/tcp6") << "header\n0: 00000000000000000000000000000000:1B63 0:0000 0A 0 0 0 0 0 123\n";
        require(mirror::receiver_listening(42, directory), "IPv6 socket ownership");
        fs::remove(base / "fd/3");
        fs::create_symlink("socket:[999]", base / "fd/3");
        require(!mirror::receiver_listening(42, directory), "Other process socket rejected");
        fs::remove_all(directory);
        require(!mirror::receiver_listening(99999999), "Exited process");

        int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
        require(socket_fd >= 0, "TCP socket");
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(7011);
        if (bind(socket_fd, reinterpret_cast<sockaddr*>(&address), sizeof address) == 0) {
            require(listen(socket_fd, 1) == 0, "Listen");
            require(mirror::receiver_listening(getpid()), "Real child socket");
            require(!mirror::receiver_listening(getppid()), "Parent cannot own our socket");
        } else std::cout << "Port 7011 busy; real socket test skipped\n";
        close(socket_fd);
        std::cout << "Native core: PIN, audio, log bounds, IPv4/IPv6 socket ownership OK\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
