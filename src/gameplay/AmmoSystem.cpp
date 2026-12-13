#include "xwe/gameplay/AmmoSystem.h"
#include <stdexcept>
#include <cmath>
#include <limits>
#include <utility>
namespace xwe::gameplay {
namespace { constexpr AmmoDefinition tiers[]={{"",AmmoQuality::Q1_Training,.65f,.55f,.85f,.50f},{"",AmmoQuality::Q2_Standard,1,1,1,1},{"",AmmoQuality::Q3_Improved,1.10f,1.08f,1.03f,1.35f},{"",AmmoQuality::Q4_Premium,1.22f,1.18f,1.07f,1.80f},{"",AmmoQuality::Q5_Specialist,1.35f,1.32f,1.12f,2.60f},{"",AmmoQuality::Q6_Prototype,1.55f,1.50f,1.18f,4.25f}}; }
XWesAmmo::XWesAmmo(AmmoDefinition d):def_(std::move(d)){if(def_.typeId.empty()||!AmmoFactory::IsValidQuality(def_.quality)||!std::isfinite(def_.damageMultiplier)||def_.damageMultiplier<=0.0f||!std::isfinite(def_.penetrationMultiplier)||def_.penetrationMultiplier<=0.0f||!std::isfinite(def_.velocityMultiplier)||def_.velocityMultiplier<=0.0f||!std::isfinite(def_.priceMultiplier)||def_.priceMultiplier<=0.0f)throw std::invalid_argument("invalid ammo definition");}
bool AmmoFactory::IsValidQuality(AmmoQuality q)noexcept{auto n=static_cast<unsigned>(q);return n>=1&&n<=6;}
const AmmoDefinition& AmmoFactory::Defaults(AmmoQuality q){if(!IsValidQuality(q))throw std::out_of_range("quality tier must be 1..6");return tiers[static_cast<unsigned>(q)-1];}
std::unique_ptr<XWesAmmo> AmmoFactory::Create(std::string_view id,AmmoQuality q)const{if(id.empty()||!IsValidQuality(q))return {};std::string s(id);switch(q){case AmmoQuality::Q1_Training:return std::make_unique<XWesAmmoQ1>(std::move(s));case AmmoQuality::Q2_Standard:return std::make_unique<XWesAmmoQ2>(std::move(s));case AmmoQuality::Q3_Improved:return std::make_unique<XWesAmmoQ3>(std::move(s));case AmmoQuality::Q4_Premium:return std::make_unique<XWesAmmoQ4>(std::move(s));case AmmoQuality::Q5_Specialist:return std::make_unique<XWesAmmoQ5>(std::move(s));case AmmoQuality::Q6_Prototype:return std::make_unique<XWesAmmoQ6>(std::move(s));}return {};}
bool AmmoInventory::Add(std::string id,AmmoQuality q,int n){if(id.empty()||!AmmoFactory::IsValidQuality(q)||n<=0)return false;Key key{std::move(id),q};auto it=stock_.find(key);if(it==stock_.end()){stock_.emplace(std::move(key),n);return true;}if(it->second>std::numeric_limits<int>::max()-n)return false;it->second+=n;return true;}
bool AmmoInventory::Consume(std::string_view id,AmmoQuality q,int n){if(n<=0||!AmmoFactory::IsValidQuality(q))return false;auto i=stock_.find(Key{std::string(id),q});if(i==stock_.end()||i->second<n)return false;i->second-=n;if(!i->second)stock_.erase(i);return true;}
int AmmoInventory::Count(std::string_view id,AmmoQuality q)const noexcept{auto i=stock_.find(Key{std::string(id),q});return i==stock_.end()?0:i->second;}
}