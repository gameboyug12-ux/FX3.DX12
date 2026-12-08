#include "XWe/SDK/EngineSDK.hpp"
#include <mutex>
#include <unordered_map>
#include <utility>

#if defined(_WIN32)
#include <Windows.h>
#endif

namespace XWe::SDK
{
struct EngineSDK::Impl
{
    struct LoadedModule
    {
#if defined(_WIN32)
        HMODULE library = nullptr;
#endif
        IEngineModule* instance = nullptr;
        DestroyModuleFn destroy = nullptr;
        std::string name;
        bool initialized = false;
    };

    mutable std::mutex mutex;
    std::unordered_map<std::string, LoadedModule> modules;
    std::unordered_map<std::string, void*> services;
};

EngineSDK::EngineSDK() : impl(std::make_unique<Impl>()) {}
EngineSDK::~EngineSDK() { UnloadAll(); }

ModuleLoadResult EngineSDK::LoadModule(const std::wstring& dllPath)
{
    ModuleLoadResult result;
#if !defined(_WIN32)
    (void)dllPath;
    result.error = "Dynamic engine modules are currently supported on Windows only.";
    return result;
#else
    if (dllPath.empty())
    {
        result.error = "DLL path cannot be empty.";
        return result;
    }

    HMODULE library = LoadLibraryW(dllPath.c_str());
    if (!library)
    {
        result.error = "LoadLibraryW failed with Win32 error " + std::to_string(GetLastError());
        return result;
    }

    auto descriptorFn = reinterpret_cast<GetModuleDescriptorFn>(
        GetProcAddress(library, "XWeGetModuleDescriptor"));
    auto createFn = reinterpret_cast<CreateModuleFn>(
        GetProcAddress(library, "XWeCreateModule"));
    auto destroyFn = reinterpret_cast<DestroyModuleFn>(
        GetProcAddress(library, "XWeDestroyModule"));

    if (!descriptorFn || !createFn || !destroyFn)
    {
        FreeLibrary(library);
        result.error = "DLL is missing one or more required XWe module exports.";
        return result;
    }

    const ModuleDescriptor* descriptor = nullptr;
    try { descriptor = descriptorFn(); }
    catch (...) { FreeLibrary(library); result.error = "Module descriptor export threw."; return result; }

    if (!descriptor || descriptor->abiVersion != ModuleAbiVersion
        || !descriptor->name || !descriptor->version
        || descriptor->name[0] == '\0' || descriptor->version[0] == '\0')
    {
        FreeLibrary(library);
        result.error = "Invalid module descriptor or incompatible module ABI.";
        return result;
    }

    std::string moduleName;
    try { moduleName = descriptor->name; }
    catch (...) { FreeLibrary(library); result.error = "Could not copy module descriptor strings."; return result; }

    {
        std::lock_guard lock(impl->mutex);
        if (impl->modules.contains(moduleName))
        {
            FreeLibrary(library);
            result.moduleName = moduleName;
            result.error = "A module with this name is already loaded.";
            return result;
        }
    }

    IEngineModule* instance = nullptr;
    try { instance = createFn(); }
    catch (...) { FreeLibrary(library); result.error = "Module factory threw an exception."; return result; }
    if (!instance)
    {
        FreeLibrary(library);
        result.error = "Module factory returned null.";
        return result;
    }

    std::string initializeError;
    bool initialized = false;
    try { initialized = instance->Initialize(*this, initializeError); }
    catch (...) { initializeError = "Module Initialize() threw an exception."; }

    if (!initialized)
    {
        try { instance->Shutdown(); } catch (...) {}
        try { destroyFn(instance); } catch (...) {}
        FreeLibrary(library);
        result.moduleName = moduleName;
        result.error = initializeError.empty() ? "Module initialization failed." : initializeError;
        return result;
    }

    Impl::LoadedModule loaded;
    loaded.library = library;
    loaded.instance = instance;
    loaded.destroy = destroyFn;
    loaded.name = moduleName;
    loaded.initialized = true;

    {
        std::lock_guard lock(impl->mutex);
        const auto [iterator, inserted] = impl->modules.emplace(moduleName, std::move(loaded));
        if (!inserted)
        {
            // A concurrent load won the race. Tear down this instance outside the registry.
            try { instance->Shutdown(); } catch (...) {}
            try { destroyFn(instance); } catch (...) {}
            FreeLibrary(library);
            result.moduleName = moduleName;
            result.error = "A concurrent load registered this module name first.";
            return result;
        }
    }

    result.success = true;
    result.moduleName = std::move(moduleName);
    return result;
#endif
}

bool EngineSDK::UnloadModule(std::string_view moduleName, std::string& error)
{
    Impl::LoadedModule loaded;
    {
        std::lock_guard lock(impl->mutex);
        const auto iterator = impl->modules.find(std::string(moduleName));
        if (iterator == impl->modules.end())
        {
            error = "Module is not loaded.";
            return false;
        }
        loaded = std::move(iterator->second);
        impl->modules.erase(iterator);
    }

    if (loaded.instance && loaded.initialized)
    {
        try { loaded.instance->Shutdown(); }
        catch (...) { error = "Module Shutdown() threw; unload continued."; }
    }
    if (loaded.instance && loaded.destroy)
    {
        try { loaded.destroy(loaded.instance); }
        catch (...) { error = "Module destroy export threw; DLL unload may be unsafe."; }
    }
#if defined(_WIN32)
    if (loaded.library && !FreeLibrary(loaded.library))
    {
        error = "FreeLibrary failed with Win32 error " + std::to_string(GetLastError());
        return false;
    }
#endif
    return true;
}

void EngineSDK::UnloadAll() noexcept
{
    for (;;)
    {
        std::string name;
        {
            std::lock_guard lock(impl->mutex);
            if (impl->modules.empty()) break;
            name = impl->modules.begin()->first;
        }
        std::string ignored;
        (void)UnloadModule(name, ignored);
    }
}

std::vector<std::string> EngineSDK::LoadedModules() const
{
    std::lock_guard lock(impl->mutex);
    std::vector<std::string> names;
    names.reserve(impl->modules.size());
    for (const auto& [name, module] : impl->modules)
    {
        (void)module;
        names.push_back(name);
    }
    return names;
}

void* EngineSDK::QueryService(std::string_view serviceId) noexcept
{
    std::lock_guard lock(impl->mutex);
    const auto iterator = impl->services.find(std::string(serviceId));
    return iterator == impl->services.end() ? nullptr : iterator->second;
}

bool EngineSDK::RegisterService(std::string_view serviceId, void* service)
{
    if (serviceId.empty() || !service) return false;
    std::lock_guard lock(impl->mutex);
    return impl->services.emplace(std::string(serviceId), service).second;
}

void EngineSDK::UnregisterService(std::string_view serviceId, void* service) noexcept
{
    std::lock_guard lock(impl->mutex);
    const auto iterator = impl->services.find(std::string(serviceId));
    if (iterator != impl->services.end() && iterator->second == service)
        impl->services.erase(iterator);
}
}
