#pragma once
#include <cstdint>\n#include <filesystem>
#include <functional>
#include <string>
#include <vector>
namespace xwe::gameplay {
struct ArmorMetaPart { std::filesystem::path modelPath; float position[3]{}; };
struct ArmorMetaDefinition {
 std::string name; int xmlId=-1, level=0; int partCount=0;
 bool vest=false, allAccess=true; std::vector<ArmorMetaPart> parts;
};
class ArmorMetaLoader {
public:
 using ModelHandle=std::uint64_t;
 using LoadModel=std::function<bool(const std::filesystem::path&,ModelHandle&,std::string&)>;
 using AttachModel=std::function<bool(void* player,ModelHandle,const float position[3],std::string&)>;
 using DetachModel=std::function<void(void* player,ModelHandle)>;
 bool ParseFile(const std::filesystem::path&,std::vector<ArmorMetaDefinition>&,std::string* error=nullptr) const;
 bool LoadAndEquip(const ArmorMetaDefinition&,void* player,const LoadModel&,const AttachModel&,std::vector<ModelHandle>& attached,std::string* error=nullptr) const;
 void Unequip(void* player,const DetachModel&,std::vector<ModelHandle>& attached) const;
};
}
