#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#if defined(_WIN32)
#  if defined(XWE_SDK_BUILD)
#    define XWE_SDK_API __declspec(dllexport)
#  else
#    define XWE_SDK_API __declspec(dllimport)
#  endif
#else
#  define XWE_SDK_API
#endif

namespace XWe::SDK
{
    inline constexpr std::uint32_t ModuleAbiVersion = 1;

    struct ModuleDescriptor
    {
        std::uint32_t abiVersion = ModuleAbiVersion;
        const char* name = nullptr;
        const char* version = nullptr;
        const char* buildId = nullptr;
    };

    class IEngineServices
    {
    public:
        virtual ~IEngineServices() = default;
        virtual void* QueryService(std::string_view serviceId) noexcept = 0;
        virtual bool RegisterService(std::string_view serviceId, void* service) = 0;
        virtual void UnregisterService(std::string_view serviceId, void* service) noexcept = 0;
    };

    class IEngineModule
    {
    public:
        virtual ~IEngineModule() = default;
        virtual bool Initialize(IEngineServices& services, std::string& error) = 0;
        virtual void Shutdown() noexcept = 0;
    };

    using GetModuleDescriptorFn = const ModuleDescriptor* (*)();
    using CreateModuleFn = IEngineModule* (*)();
    using DestroyModuleFn = void (*)(IEngineModule*);

    // Implement these three C-linkage exports in a third-party/engine plugin DLL.
    // Keep the C++ interface and compiler toolset consistent across the ABI boundary.
    #define XWE_DEFINE_MODULE(DescriptorSymbol, CreateSymbol, DestroySymbol) \
        extern "C" __declspec(dllexport) const ::XWe::SDK::ModuleDescriptor* DescriptorSymbol() \
        { return &g_XWeModuleDescriptor; } \
        extern "C" __declspec(dllexport) ::XWe::SDK::IEngineModule* CreateSymbol() \
        { return new YourModuleType(); } \
        extern "C" __declspec(dllexport) void DestroySymbol(::XWe::SDK::IEngineModule* module) \
        { delete module; }

    struct ModuleLoadResult
    {
        bool success = false;
        std::string moduleName;
        std::string error;
    };

    class XWE_SDK_API EngineSDK final : public IEngineServices
    {
    public:
        EngineSDK();
        ~EngineSDK();
        EngineSDK(const EngineSDK&) = delete;
        EngineSDK& operator=(const EngineSDK&) = delete;

        ModuleLoadResult LoadModule(const std::wstring& dllPath);
        bool UnloadModule(std::string_view moduleName, std::string& error);
        void UnloadAll() noexcept;
        [[nodiscard]] std::vector<std::string> LoadedModules() const;

        void* QueryService(std::string_view serviceId) noexcept override;
        bool RegisterService(std::string_view serviceId, void* service) override;
        void UnregisterService(std::string_view serviceId, void* service) noexcept override;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
