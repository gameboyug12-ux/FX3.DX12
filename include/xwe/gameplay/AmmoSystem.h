#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
namespace xwe::gameplay {
enum class AmmoQuality : std::uint8_t { Q1_Training=1,Q2_Standard,Q3_Improved,Q4_Premium,Q5_Specialist,Q6_Prototype };
struct AmmoDefinition { std::string typeId; AmmoQuality quality{AmmoQuality::Q2_Standard}; float damageMultiplier{1}, penetrationMultiplier{1}, velocityMultiplier{1}, priceMultiplier{1}; };
class XWesAmmo { public: explicit XWesAmmo(AmmoDefinition); virtual ~XWesAmmo()=default; virtual std::string_view className() const noexcept{return "XWesAmmo";} const AmmoDefinition& definition() const noexcept{return def_;} AmmoQuality quality() const noexcept{return def_.quality;} std::string_view typeId() const noexcept{return def_.typeId;} private: AmmoDefinition def_; };
class AmmoFactory { public: std::unique_ptr<XWesAmmo>Create(std::string_view,AmmoQuality)const; static const AmmoDefinition& Defaults(AmmoQuality); static bool IsValidQuality(AmmoQuality)noexcept; };
#define XWES_AMMO_CLASS(C,Q) class C final:public XWesAmmo { public: explicit C(std::string id):XWesAmmo(make(std::move(id))){} std::string_view className()const noexcept override{return #C;} private: static AmmoDefinition make(std::string id){auto d=AmmoFactory::Defaults(AmmoQuality::Q);d.typeId=std::move(id);return d;} };
XWES_AMMO_CLASS(XWesAmmoQ1,Q1_Training) XWES_AMMO_CLASS(XWesAmmoQ2,Q2_Standard) XWES_AMMO_CLASS(XWesAmmoQ3,Q3_Improved) XWES_AMMO_CLASS(XWesAmmoQ4,Q4_Premium) XWES_AMMO_CLASS(XWesAmmoQ5,Q5_Specialist) XWES_AMMO_CLASS(XWesAmmoQ6,Q6_Prototype)
#undef XWES_AMMO_CLASS
class AmmoInventory { public: bool Add(std::string,AmmoQuality,int); bool Consume(std::string_view,AmmoQuality,int); int Count(std::string_view,AmmoQuality)const noexcept; private: struct Key{std::string id;AmmoQuality q;bool operator<(const Key&o)const noexcept{return id<o.id||(id==o.id&&q<o.q);}};std::map<Key,int> stock_; };
}