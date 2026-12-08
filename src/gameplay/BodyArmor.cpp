#include "xwe/gameplay/BodyArmor.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
namespace xwe::gameplay {
XWesBodyArmor::XWesBodyArmor(ArmorConfig c):config_(std::move(c)),currentDurability_(config_.durability){if(config_.id.empty()||!std::isfinite(config_.durability)||config_.durability<=0||!std::isfinite(config_.protection)||config_.protection<0||config_.protection>1||!std::isfinite(config_.mobilityPenalty)||config_.mobilityPenalty<0||config_.mobilityPenalty>1||!std::isfinite(config_.weightKg)||config_.weightKg<0)throw std::invalid_argument("invalid body armor config");}
ArmorSnapshot XWesBodyArmor::snapshot()const noexcept{return {currentDurability_,config_.durability,config_.protection,config_.mobilityPenalty,config_.weightKg,currentDurability_<=0};}
float XWesBodyArmor::ApplyIncomingDamage(float damage,float penetration)noexcept{if(!std::isfinite(damage)||damage<=0||!std::isfinite(penetration)||currentDurability_<=0)return std::max(0.0f,damage);penetration=std::clamp(penetration,0.0f,1.0f);const float effective=config_.protection*(1.0f-penetration);const float absorbed=damage*effective;currentDurability_=std::max(0.0f,currentDurability_-absorbed*0.12f);return damage-absorbed;}
bool XWesBodyArmor::Repair(float amount)noexcept{if(!std::isfinite(amount)||amount<=0)return false;currentDurability_=std::min(config_.durability,currentDurability_+amount);return true;}
bool XWesBodyArmor::SetProtection(float value)noexcept{if(!std::isfinite(value)||value<0||value>1)return false;config_.protection=value;return true;}
bool ArmorInventory::Equip(ArmorSlot slot,std::string id){if(id.empty())return false;slots_[slot]=std::move(id);return true;}
bool ArmorInventory::Unequip(ArmorSlot slot){return slots_.erase(slot)>0;}
std::string_view ArmorInventory::Equipped(ArmorSlot slot)const noexcept{auto i=slots_.find(slot);return i==slots_.end()?std::string_view{}:std::string_view(i->second);}
}
