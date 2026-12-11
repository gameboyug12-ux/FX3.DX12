#include "XWe/Rendering/ResidencyBudget.hpp"
#include <algorithm>

namespace XWe::Rendering {
bool ResidencyBudget::Register(std::string key,std::uint64_t bytes,std::uint32_t priority,EvictCallback evict) {
    std::lock_guard lock(mutex_);
    if (entries_.contains(key) || bytes>budget_ || resident_>budget_-bytes) return false;
    entries_.emplace(std::move(key),Entry{bytes,0,priority,std::move(evict)});
    resident_+=bytes;
    return true;
}
void ResidencyBudget::Touch(const std::string& key,std::uint64_t frame) {
    std::lock_guard lock(mutex_); auto it=entries_.find(key); if(it!=entries_.end()) it->second.last_frame=frame;
}
void ResidencyBudget::Remove(const std::string& key) {
    std::lock_guard lock(mutex_); auto it=entries_.find(key); if(it==entries_.end()) return;
    resident_-=it->second.bytes; entries_.erase(it);
}
std::uint64_t ResidencyBudget::ResidentBytes() const { std::lock_guard lock(mutex_); return resident_; }
std::uint64_t ResidencyBudget::BudgetBytes() const { std::lock_guard lock(mutex_); return budget_; }
std::uint64_t ResidencyBudget::EvictTo(std::uint64_t target) {
    std::vector<std::pair<std::string,Entry>> victims;
    {
        std::lock_guard lock(mutex_);
        if(target>=resident_) return 0;
        std::vector<std::string> keys; keys.reserve(entries_.size());
        for(const auto& [k,e]:entries_) keys.push_back(k);
        std::sort(keys.begin(),keys.end(),[this](const auto&a,const auto&b){
            const auto& x=entries_.at(a); const auto& y=entries_.at(b);
            if(x.priority!=y.priority) return x.priority<y.priority;
            return x.last_frame<y.last_frame;
        });
        for(const auto& k:keys) {
            if(resident_<=target) break;
            auto it=entries_.find(k); if(it==entries_.end()) continue;
            resident_-=it->second.bytes; victims.emplace_back(k,it->second); entries_.erase(it);
        }
    }
    for(auto& [key,entry]:victims) if(entry.evict) entry.evict(key);
    std::uint64_t freed=0; for(const auto& v:victims) freed+=v.second.bytes;
    return freed;
}
} // namespace XWe::Rendering
