#pragma once
#include <filesystem>
#include <string>
#include <string_view>

namespace xwe::platform {

// OS-neutral file access contract. Paths are interpreted by the selected backend.
class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    virtual bool ReadAllText(const std::filesystem::path&, std::string&, std::string* error=nullptr) const = 0;
    virtual bool Exists(const std::filesystem::path&) const = 0;
    virtual std::filesystem::path Resolve(const std::filesystem::path& base,
                                          const std::filesystem::path& relative) const = 0;
};

// Native host implementation (uses the platform's standard filesystem APIs).
class NativeFileSystem final : public IFileSystem {
public:
    bool ReadAllText(const std::filesystem::path&, std::string&, std::string* error=nullptr) const override;
    bool Exists(const std::filesystem::path&) const override;
    std::filesystem::path Resolve(const std::filesystem::path& base,
                                  const std::filesystem::path& relative) const override;
};

} // namespace xwe::platform
