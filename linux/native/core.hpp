#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include <sys/types.h>

namespace mirror {
constexpr std::size_t log_limit = 8192;
std::string make_pin();
std::vector<std::string> engine_arguments(const std::string& executable, const std::string& pin, bool audio);
bool receiver_listening(pid_t pid, const std::string& proc = "/proc");
class LogTail {
    std::string bytes_;
public:
    LogTail() { bytes_.reserve(log_limit); }
    void append(const char* data, std::size_t size);
    const std::string& bytes() const { return bytes_; }
};
}
