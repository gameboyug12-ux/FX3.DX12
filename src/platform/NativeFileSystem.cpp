#include "xwe/platform/IFileSystem.h"
#include "XWe/HAL.h"
#include <fstream>
#include <iterator>
#include <system_error>

namespace xwe::platform {
bool NativeFileSystem::ReadAllText(const std::filesystem::path& path, std::string& out, std::string* error) const {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) { if (error) *error = "failed to open: " + path.string(); return false; }
    std::string data((std::istreambuf_iterator<char>(stream)), {});
    if (stream.bad()) { if (error) *error = "failed reading: " + path.string(); return false; }
    out = std::move(data);
    return true;
}
bool NativeFileSystem::Exists(const std::filesystem::path& path) const {
    const auto encoded = path.u8string();
    const std::string utf8(reinterpret_cast<const char*>(encoded.data()), encoded.size());
    return XWeHALFileExists(utf8.c_str()) != 0;
}
std::filesystem::path NativeFileSystem::Resolve(const std::filesystem::path& base,
                                               const std::filesystem::path& relative) const {
    if (relative.is_absolute()) return relative.lexically_normal();
    return (base / relative).lexically_normal();
}
}
