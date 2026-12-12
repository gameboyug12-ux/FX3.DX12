#pragma once
#include "xwe/gameplay/AmmoSystem.h"
#include "xwe/gameplay/BodyArmor.h"
#include "xwe/gameplay/WeaponSystem.h"
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>
namespace xwe::gameplay {
struct MetaRecord { std::string kind,id; std::map<std::string,std::string> fields; std::filesystem::path source; };
class MetaCatalog {
public:
 bool LoadDirectory(const std::filesystem::path&,std::string* error=nullptr);
 const MetaRecord* Find(std::string_view kind,std::string_view id)const noexcept;
 std::vector<MetaRecord> List(std::string_view kind={})const;
 bool CreateArmor(const MetaRecord&,ArmorConfig&,std::string* error=nullptr)const;
 bool CreateAmmo(const MetaRecord&,AmmoDefinition&,std::string* error=nullptr)const;
 bool CreateWeapon(const MetaRecord&,WeaponConfig&,std::string* error=nullptr)const;
private: std::map<std::string,MetaRecord,std::less<>> records_;
};
}