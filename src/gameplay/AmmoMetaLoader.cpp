#include "xwe/gameplay/AmmoMetaLoader.h"
#include <fstream>
#include <iterator>
#include <regex>
#include <string>

namespace xwe::gameplay {
namespace {
bool readQuoted(const std::string& text, const std::string& key, std::string& value) {
    const std::regex re(key + R"rx(\s*=\s*"([^"]*)")rx");
    std::smatch match;
    if (!std::regex_search(text, match, re)) return false;
    value = match[1].str();
    return true;
}
bool readInt(const std::string& text, const std::string& key, int& value) {
    const std::regex re(key + R"rx(\s*=\s*([0-9]+))rx");
    std::smatch match;
    if (!std::regex_search(text, match, re)) return false;
    try { value = std::stoi(match[1].str()); } catch (...) { return false; }
    return true;
}
std::filesystem::path expandRoot(std::string raw, const std::filesystem::path& root) {
    if (raw.rfind("$root", 0) == 0) {
        raw.erase(0, 5);
        while (!raw.empty() && (raw.front() == '/' || raw.front() == '\\')) raw.erase(raw.begin());
        return (root / raw).lexically_normal();
    }
    return std::filesystem::path(raw).lexically_normal();
}
}
bool AmmoMetaLoader::ParseFile(const std::filesystem::path& file,
                               std::vector<AmmoCaliberDefinition>& out,
                               std::string* error,
                               const std::filesystem::path& assetRoot) const {
    std::ifstream in(file, std::ios::binary);
    if (!in) { if (error) *error = "cannot open " + file.string(); return false; }
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    if (text.find("<ammo>") == std::string::npos || text.find("</ammo>") == std::string::npos) {
        if (error) *error = "expected <ammo> root";
        return false;
    }

    std::vector<AmmoCaliberDefinition> parsed;
    const std::regex caliberRe(R"rx(<caliber\s*\.\s*<name\s*=\s*"([^"]+)"\s*,\s*id\s*=\s*([0-9]+)\s*>>([\s\S]*?)</caliber\s*>)rx");
    for (std::sregex_iterator it(text.begin(), text.end(), caliberRe), end; it != end; ++it) {
        AmmoCaliberDefinition d;
        d.name = (*it)[1].str();
        try { d.id = std::stoi((*it)[2].str()); } catch (...) {
            if (error) *error = "invalid caliber id for " + d.name;
            return false;
        }
        const std::string body = (*it)[3].str();
        std::smatch cfg;
        const std::regex cfgRe(R"rx(<model\.cfg\s+count\s*=\s*([0-9]+)\s*,\s*format\s*=\s*([A-Za-z0-9_]+)\s*>)rx");
        if (!std::regex_search(body, cfg, cfgRe)) {
            if (error) *error = "missing model.cfg in caliber " + d.name;
            return false;
        }
        try { d.modelCount = std::stoi(cfg[1].str()); } catch (...) {
            if (error) *error = "invalid model count for " + d.name;
            return false;
        }
        d.format = cfg[2].str();
        if (d.modelCount < 1 || d.modelCount > 64) {
            if (error) *error = "model count must be in range 1..64 for " + d.name;
            return false;
        }

        std::smatch paths;
        const std::regex pathsRe(R"rx(<\.paths\s*=\s*\{([\s\S]*?)\}\s*>)rx");
        if (!std::regex_search(body, paths, pathsRe)) {
            if (error) *error = "missing .paths block in " + d.name;
            return false;
        }
        const std::string pathBlock = paths[1].str();
        const std::regex pathRe(R"rx(<\s*"([^"]+)"\s*,\s*name\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*>)rx");
        for (std::sregex_iterator pi(pathBlock.begin(), pathBlock.end(), pathRe), pe; pi != pe; ++pi) {
            d.models.push_back({expandRoot((*pi)[1].str(), assetRoot), (*pi)[2].str()});
        }
        if (static_cast<int>(d.models.size()) != d.modelCount) {
            if (error) *error = "model count mismatch in " + d.name + ": declared " +
                                std::to_string(d.modelCount) + ", found " + std::to_string(d.models.size());
            return false;
        }

        std::smatch names;
        if (!std::regex_search(body, names, std::regex(R"rx(<names\s*>([\s\S]*?)</names\s*>)rx"))) {
            if (error) *error = "missing <names> section in " + d.name;
            return false;
        }
        const std::string nameBlock = names[1].str();
        const std::regex variantRe(R"rx(<name\s*=\s*"([^"]+)"\s+lvl\s*=\s*([0-9]+)\s*>)rx");
        for (std::sregex_iterator ni(nameBlock.begin(), nameBlock.end(), variantRe), ne; ni != ne; ++ni) {
            int level = 0;
            try { level = std::stoi((*ni)[2].str()); } catch (...) {
                if (error) *error = "invalid ammo level in " + d.name;
                return false;
            }
            if (level < 1 || level > 6) {
                if (error) *error = "ammo lvl must be 1..6 in " + d.name;
                return false;
            }
            d.variants.push_back({(*ni)[1].str(), level});
        }
        if (d.variants.empty()) {
            if (error) *error = "no ammo variants found in " + d.name;
            return false;
        }
        parsed.push_back(std::move(d));
    }
    if (parsed.empty()) {
        if (error) *error = "no <caliber.<name=...,id=...>> entries found";
        return false;
    }
    out = std::move(parsed);
    return true;
}

bool AmmoMetaLoader::LoadModels(const AmmoCaliberDefinition& definition, const LoadModel& load,
                               std::vector<ModelHandle>& handles, std::string* error) const {
    if (!load) { if (error) *error = "model loader callback is required"; return false; }
    if (definition.modelCount <= 0 || definition.models.size() != static_cast<std::size_t>(definition.modelCount)) {
        if (error) *error = "invalid modelCount/models configuration";
        return false;
    }
    for (const auto& model : definition.models) {
        ModelHandle handle{};
        std::string callbackError;
        if (!load(model.path, model.role, handle, callbackError)) {
            if (error) *error = callbackError.empty() ? "failed loading " + model.path.string() : callbackError;
            return false;
        }
        handles.push_back(handle);
    }
    return true;
}
}
