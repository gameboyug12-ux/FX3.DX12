#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace XWe::Rendering {

// CPU-side residency accounting/eviction policy. Resource creation and actual
// D3D12 residency calls remain owned by the backend integration layer.
class ResidencyBudget final {
public:
    using EvictCallback = std::function<void(const std::string&)>;
    explicit ResidencyBudget(std::uint64_t budget_bytes) : budget_(budget_bytes) {}
    void SetBudget(std::uint64_t bytes) { std::lock_guard lock(mutex_); budget_=bytes; }
    bool Register(std::string key, std::uint64_t bytes, std::uint32_t priority, EvictCallback evict);
    void Touch(const std::string& key, std::uint64_t frame);
    void Remove(const std::string& key);
    [[nodiscard]] std::uint64_t ResidentBytes() const;
    [[nodiscard]] std::uint64_t BudgetBytes() const;
    // Evicts least-recently-used low-priority entries until target bytes are freed.
    std::uint64_t EvictTo(std::uint64_t target_resident_bytes);
private:
    struct Entry { std::uint64_t bytes=0, last_frame=0; std::uint32_t priority=0; EvictCallback evict; };
    mutable std::mutex mutex_;
    std::uint64_t budget_=0, resident_=0;
    std::unordered_map<std::string,Entry> entries_;
};
} // namespace XWe::Rendering
