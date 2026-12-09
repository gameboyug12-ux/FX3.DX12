#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace xwe::gameplay {
struct AmmoModelPart { std::filesystem::path path; std::string role; };
struct AmmoVariant { std::string name; int level=0; };
struct AmmoCaliberDefinition {
 std::string name,format; int id=-1,modelCount=0;
 std::vector<AmmoModelPart> models;
 std::vector<AmmoVariant> variants;
};
class AmmoMetaLoader {
public:
 bool ParseFile(const std::filesystem::path&,std::vector<AmmoCaliberDefinition>&,std::string* error=nullptr) const;
};
}
