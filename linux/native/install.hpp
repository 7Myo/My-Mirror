#pragma once
#include <filesystem>
namespace mirror {
void install_for_user(bool uninstall, const std::filesystem::path& prefix = {});
}
