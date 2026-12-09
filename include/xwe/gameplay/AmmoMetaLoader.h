#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace xwe::gameplay {
struct AmmoModelPart { std::filesystem::path path; std::string role; };
struct AmmoVariant { std::string name; int level = 0; };
struct AmmoCaliberDefinition {
    std::string name, format;
    int id = -1, modelCount = 0;
    std::vector<AmmoModelPart> models;
    std::vector<AmmoVariant> variants;
};

class AmmoMetaLoader {
public:
    using ModelHandle = std::uint64_t;
    using LoadModel = std::function<bool(const std::filesystem::path&, std::string_view role,
                                        ModelHandle&, std::string& error)>;

    bool ParseFile(const std::filesystem::path& file,
                   std::vector<AmmoCaliberDefinition>& out,
                   std::string* error = nullptr,
                   const std::filesystem::path& assetRoot = {}) const;

    bool LoadModels(const AmmoCaliberDefinition& definition, const LoadModel& load,
                    std::vector<ModelHandle>& handles, std::string* error = nullptr) const;
};
}
