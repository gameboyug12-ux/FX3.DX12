#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
namespace xwe::gameplay {
enum class ArmorSlot : std::uint8_t { Head, Torso, Arms, Legs };
enum class ArmorMaterial : std::uint8_t { Fabric, Ceramic, Composite, Steel, Titanium };
enum class ArmorQuality : std::uint8_t { Q1, Q2, Q3, Q4, Q5, Q6 };
struct ArmorConfig { std::string id; ArmorSlot slot{ArmorSlot::Torso}; ArmorMaterial material{ArmorMaterial::Composite}; ArmorQuality quality{ArmorQuality::Q2}; float durability{100}; float protection{0.25f}; float mobilityPenalty{0.0f}; float weightKg{2.0f}; float priceMultiplier{1.0f}; };
struct ArmorSnapshot { float durability; float maxDurability; float protection; float mobilityPenalty; float weightKg; float priceMultiplier; bool broken; };
struct ArmorQualityProfile { float protection; float durability; float weight; float mobility; float price; };\nArmorQualityProfile GetArmorQualityProfile(ArmorQuality) noexcept;\nclass XWesBodyArmor {
public:
 explicit XWesBodyArmor(ArmorConfig); virtual ~XWesBodyArmor()=default;
 virtual std::string_view className()const noexcept=0;
 const ArmorConfig& config()const noexcept{return config_;}
 ArmorSnapshot snapshot()const noexcept;
 float ApplyIncomingDamage(float damage,float penetration=0.0f)noexcept;
 bool Repair(float amount)noexcept;
 bool SetProtection(float value)noexcept;
private: ArmorConfig config_; float currentDurability_;
};
#define XWES_ARMOR_CLASS(C,S) class C final:public XWesBodyArmor{public:explicit C(ArmorConfig c):XWesBodyArmor(adjust(std::move(c))){} std::string_view className()const noexcept override{return #C;}private:static ArmorConfig adjust(ArmorConfig c){c.slot=ArmorSlot::S;return c;}};
XWES_ARMOR_CLASS(XWesHelmet,Head) XWES_ARMOR_CLASS(XWesVest,Torso) XWES_ARMOR_CLASS(XWesArmArmor,Arms) XWES_ARMOR_CLASS(XWesLegArmor,Legs)
#undef XWES_ARMOR_CLASS
class ArmorInventory { public: bool Equip(ArmorSlot,std::string armorId); bool Unequip(ArmorSlot); std::string_view Equipped(ArmorSlot)const noexcept; private: std::map<ArmorSlot,std::string> slots_; };
}
