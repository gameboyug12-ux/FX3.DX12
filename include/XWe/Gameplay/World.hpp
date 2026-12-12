#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <typeinfo>
#include <vector>
#include <typeindex>
#include <unordered_map>
#include <utility>

#if defined(_WIN32)
#  if defined(XWE_GAMEPLAY_BUILD)
#    define XWE_GAMEPLAY_API __declspec(dllexport)
#  else
#    define XWE_GAMEPLAY_API __declspec(dllimport)
#  endif
#else
#  define XWE_GAMEPLAY_API
#endif

namespace XWe::Gameplay {

struct EntityId {
    std::uint32_t index = UINT32_MAX;
    std::uint32_t generation = 0;

    [[nodiscard]] bool IsValid() const noexcept {
        return index != UINT32_MAX && generation != 0;
    }

    friend bool operator==(EntityId left, EntityId right) noexcept {
        return left.index == right.index && left.generation == right.generation;
    }
};

class XWE_GAMEPLAY_API World final {
public:
    World();
    ~World();

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) noexcept;
    World& operator=(World&&) noexcept;

    [[nodiscard]] EntityId CreateEntity();
    bool DestroyEntity(EntityId entity);
    [[nodiscard]] bool IsAlive(EntityId entity) const noexcept;
    [[nodiscard]] std::uint32_t EntityCount() const noexcept;
    void Clear();

    template<class T, class... Args>
    T& Emplace(EntityId entity, Args&&... args) {
        if (!IsAlive(entity)) {
            throw std::invalid_argument("Emplace called with a stale EntityId");
        }
        auto& storage = GetOrCreateStorage<T>();
        auto [iterator, inserted] = storage.values.try_emplace(
            entity.index, std::forward<Args>(args)...);
        if (!inserted) {
            throw std::logic_error("Entity already owns this component type");
        }
        return iterator->second;
    }

    template<class T>
    [[nodiscard]] T* Get(EntityId entity) noexcept {
        if (!IsAlive(entity)) {
            return nullptr;
        }
        auto* storage = FindStorage<T>();
        if (storage == nullptr) {
            return nullptr;
        }
        auto iterator = storage->values.find(entity.index);
        return iterator == storage->values.end() ? nullptr : &iterator->second;
    }

    template<class T>
    [[nodiscard]] const T* Get(EntityId entity) const noexcept {
        if (!IsAlive(entity)) {
            return nullptr;
        }
        const auto* storage = FindStorage<T>();
        if (storage == nullptr) {
            return nullptr;
        }
        auto iterator = storage->values.find(entity.index);
        return iterator == storage->values.end() ? nullptr : &iterator->second;
    }

    template<class T>
    bool Remove(EntityId entity) noexcept {
        if (!IsAlive(entity)) {
            return false;
        }
        auto* storage = FindStorage<T>();
        return storage != nullptr && storage->values.erase(entity.index) != 0;
    }

private:
    struct StorageBase {
        virtual ~StorageBase() = default;
        virtual void Erase(std::uint32_t index) noexcept = 0;
        virtual void Clear() noexcept = 0;
    };

    template<class T>
    struct Storage final : StorageBase {
        std::unordered_map<std::uint32_t, T> values;
        void Erase(std::uint32_t index) noexcept override {
            values.erase(index);
        }
        void Clear() noexcept override {
            values.clear();
        }
    };

    template<class T>
    Storage<T>& GetOrCreateStorage() {
        const std::type_index key(typeid(T));
        auto iterator = storages_.find(key);
        if (iterator == storages_.end()) {
            auto storage = std::make_unique<Storage<T>>();
            auto* result = storage.get();
            storages_.emplace(key, std::move(storage));
            return *result;
        }
        return *static_cast<Storage<T>*>(iterator->second.get());
    }

    template<class T>
    Storage<T>* FindStorage() noexcept {
        auto iterator = storages_.find(std::type_index(typeid(T)));
        return iterator == storages_.end()
            ? nullptr
            : static_cast<Storage<T>*>(iterator->second.get());
    }

    template<class T>
    const Storage<T>* FindStorage() const noexcept {
        auto iterator = storages_.find(std::type_index(typeid(T)));
        return iterator == storages_.end()
            ? nullptr
            : static_cast<const Storage<T>*>(iterator->second.get());
    }

    struct Slot {
        std::uint32_t generation = 1;
        bool alive = false;
    };

    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_indices_;
    std::unordered_map<std::type_index, std::unique_ptr<StorageBase>> storages_;
    std::uint32_t alive_count_ = 0;
};

} // namespace XWe::Gameplay
