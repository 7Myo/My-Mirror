#include "core.hpp"
#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <unordered_set>
#include <sys/random.h>

namespace mirror {
std::string make_pin() {
    std::uint16_t value;
    do {
        std::size_t filled = 0;
        while (filled < sizeof value) {
            auto count = getrandom(reinterpret_cast<char*>(&value) + filled, sizeof value - filled, 0);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) throw std::system_error(errno, std::generic_category(), "Code AirPlay");
            filled += static_cast<std::size_t>(count);
        }
    } while (value >= 63000);
    return std::to_string(1000 + value % 9000);
}

std::vector<std::string> engine_arguments(const std::string& executable, const std::string& pin, bool audio) {
    // Common to UxPlay 1.68 (Ubuntu 24.04) and current versions.
    std::vector<std::string> args{executable, "-n", "My-Mirror", "-nh", "-pin", pin, "-p", "7010", "-fps", "60"};
    if (!audio) args.insert(args.end(), {"-as", "0"});
    return args;
}

void LogTail::append(const char* data, std::size_t size) {
    if (size >= log_limit) {
        bytes_.assign(data + size - log_limit, log_limit);
    } else {
        if (bytes_.size() + size > log_limit) bytes_.erase(0, bytes_.size() + size - log_limit);
        bytes_.append(data, size);
    }
}

bool receiver_listening(pid_t pid, const std::string& proc) {
    namespace fs = std::filesystem;
    const auto base = fs::path(proc) / std::to_string(pid);
    std::unordered_set<std::string> sockets;
    std::error_code error;
    fs::directory_iterator entries(base / "fd", error), end;
    if (error) return false;
    while (entries != end) {
        auto target = fs::read_symlink(entries->path(), error).string();
        if (!error && target.size() > 9 && target.compare(0, 8, "socket:[") == 0 && target.back() == ']')
            sockets.insert(target.substr(8, target.size() - 9));
        entries.increment(error);
        if (error) return false; // The process may exit while its descriptors are inspected.
    }
    if (sockets.empty()) return false;
    for (const char* family : {"tcp", "tcp6"}) {
        std::ifstream table(base / "net" / family);
        std::string row;
        std::getline(table, row);
        while (std::getline(table, row)) {
            std::istringstream fields(row);
            std::string field[10];
            bool complete = true;
            for (auto& value : field) if (!(fields >> value)) { complete = false; break; }
            if (complete && field[3] == "0A" && field[1].size() >= 5 &&
                field[1].compare(field[1].size() - 5, 5, ":1B63") == 0 && sockets.count(field[9])) return true;
        }
    }
    return false;
}
}
