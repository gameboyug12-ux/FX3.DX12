#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
namespace xwe::gameplay {
enum class AmmoQuality : std::uint8_t { Q1_Training=1,Q2_Standard,Q3_Improved,Q4_Premium,Q5_Specialist,Q6_Prototype };
struct AmmoDefinition { std::string typeId; AmmoQuality quality{AmmoQuality::Q2_Standard}; float damageMultiplier{1}, penetrationMultiplier{1}, velocityMultiplier{1}, priceMultiplier{1}; };
class XWesAmmo { public: explicit XWesAmmo(AmmoDefinition); virtual ~XWesAmmo()=default; virtual std::string_view className() const noexcept=0; const AmmoDefinition& definition() const noexcept{return def_;} AmmoQuality quality() const noexcept{return def_.quality;} std::string_view typeId() const noexcept{return def_.typeId;} private: AmmoDefinition def_; };
#define XWES_AMMO_CLASS(C,Q,D,P,V,PRICE) class C final:public XWesAmmo { public: explicit C(std::string id):XWesAmmo(make(std::move(id))){} std::string_view className()const noexcept override{return #C;} private: static AmmoDefinition make(std::string id){AmmoDefinition d;d.typeId=std::move(id);d.quality=AmmoQuality::Q;d.damageMultiplier=D;d.penetrationMultiplier=P;d.velocityMultiplier=V;d.priceMultiplier=PRICE;return d;} };
XWES_AMMO_CLASS(XWesAmmoQ1,Q1_Training,.65f,.55f,.85f,.50f) XWES_AMMO_CLASS(XWesAmmoQ2,Q2_Standard,1.0f,1.0f,1.0f,1.0f) XWES_AMMO_CLASS(XWesAmmoQ3,Q3_Improved,1.10f,1.08f,1.03f,1.35f) XWES_AMMO_CLASS(XWesAmmoQ4,Q4_Premium,1.22f,1.18f,1.07f,1.80f) XWES_AMMO_CLASS(XWesAmmoQ5,Q5_Specialist,1.35f,1.32f,1.12f,2.60f) XWES_AMMO_CLASS(XWesAmmoQ6,Q6_Prototype,1.55f,1.50f,1.18f,4.25f)
#undef XWES_AMMO_CLASS
class AmmoFactory { public: std::unique_ptr<XWesAmmo>Create(std::string_view,AmmoQuality)const; static const AmmoDefinition& Defaults(AmmoQuality); static bool IsValidQuality(AmmoQuality)noexcept; };
class AmmoInventory { public: bool Add(std::string,AmmoQuality,int); bool Consume(std::string_view,AmmoQuality,int); int Count(std::string_view,AmmoQuality)const noexcept; private: struct Key{std::string id;AmmoQuality q;bool operator<(const Key&o)const noexcept{return id<o.id||(id==o.id&&q<o.q);}};std::map<Key,int> stock_; };
}