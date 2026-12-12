#define XWE_MANAGED_RUNTIME_BUILD
#include "xwe/managed/ManagedRuntime.h"

#include <windows.h>
#include <algorithm>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace
{
    using hostfxr_handle = void*;
    using hostfxr_initialize_parameters = struct
    {
        size_t size;
        const wchar_t* host_path;
        const wchar_t* dotnet_root;
    };

    enum hostfxr_delegate_type
    {
        hdt_com_activation = 0,
        hdt_load_assembly_and_get_function_pointer = 1,
        hdt_get_function_pointer = 2,
        hdt_load_assembly = 3
    };

    using initialize_fn = int32_t(__cdecl*)(const wchar_t*, const hostfxr_initialize_parameters*, hostfxr_handle*);
    using get_delegate_fn = int32_t(__cdecl*)(hostfxr_handle, hostfxr_delegate_type, void**);
    using close_fn = int32_t(__cdecl*)(hostfxr_handle);
    using load_method_fn = int32_t(__cdecl*)(const wchar_t*, const wchar_t*, const wchar_t*,
                                              const wchar_t*, void*, void**);

    std::mutex g_mutex;
    HMODULE g_hostfxr = nullptr;
    hostfxr_handle g_context = nullptr;
    load_method_fn g_loadMethod = nullptr;
    std::wstring g_lastError;
    bool g_initialized = false;

    void SetError(const std::wstring& message) { g_lastError = message; }

    std::wstring GetEnv(const wchar_t* name)
    {
        DWORD count = GetEnvironmentVariableW(name, nullptr, 0);
        if (!count) return {};
        std::wstring value(count, L'\0');
        GetEnvironmentVariableW(name, value.data(), count);
        if (!value.empty() && value.back() == L'\0') value.pop_back();
        return value;
    }

    std::wstring FindHostFxr()
    {
        std::vector<std::filesystem::path> roots;
        const auto dotnetRoot = GetEnv(L"DOTNET_ROOT");
        if (!dotnetRoot.empty()) roots.emplace_back(dotnetRoot);
        roots.emplace_back(L"C:\\Program Files\\dotnet");
        roots.emplace_back(L"C:\\Program Files (x86)\\dotnet");

        for (const auto& root : roots)
        {
            const auto fxr = root / L"host" / L"fxr";
            std::error_code ec;
            if (!std::filesystem::exists(fxr, ec)) continue;
            std::vector<std::filesystem::path> versions;
            for (std::filesystem::directory_iterator it(fxr, ec), end; !ec && it != end; it.increment(ec))
                if (it->is_directory(ec)) versions.push_back(it->path());
            std::sort(versions.begin(), versions.end(), [](const auto& a, const auto& b)
            {
                return a.filename().wstring() > b.filename().wstring();
            });
            for (const auto& version : versions)
            {
                const auto candidate = version / L"hostfxr.dll";
                if (std::filesystem::exists(candidate, ec)) return candidate.wstring();
            }
        }
        return {};
    }
}

extern "C" int32_t XWeManagedRuntimeInitialize(const wchar_t* runtimeConfigPath)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized) return 0;
    if (!runtimeConfigPath || !*runtimeConfigPath)
    {
        SetError(L"runtimeConfigPath is null or empty.");
        return -1;
    }
    if (!std::filesystem::exists(runtimeConfigPath))
    {
        SetError(L"Runtime config file does not exist.");
        return -2;
    }

    const auto hostfxrPath = FindHostFxr();
    if (hostfxrPath.empty())
    {
        SetError(L"hostfxr.dll not found. Install the .NET Desktop/Runtime or set DOTNET_ROOT.");
        return -3;
    }
    g_hostfxr = LoadLibraryW(hostfxrPath.c_str());
    if (!g_hostfxr)
    {
        SetError(L"Failed to load hostfxr.dll.");
        return -4;
    }

    auto initialize = reinterpret_cast<initialize_fn>(GetProcAddress(g_hostfxr, "hostfxr_initialize_for_runtime_config"));
    auto getDelegate = reinterpret_cast<get_delegate_fn>(GetProcAddress(g_hostfxr, "hostfxr_get_runtime_delegate"));
    if (!initialize || !getDelegate)
    {
        SetError(L"hostfxr is missing required hosting exports.");
        FreeLibrary(g_hostfxr); g_hostfxr = nullptr;
        return -5;
    }

    hostfxr_initialize_parameters params{};
    params.size = sizeof(params);
    const int32_t initResult = initialize(runtimeConfigPath, &params, &g_context);
    if (initResult < 0 || !g_context)
    {
        SetError(L"hostfxr_initialize_for_runtime_config failed.");
        FreeLibrary(g_hostfxr); g_hostfxr = nullptr;
        return initResult ? initResult : -6;
    }

    const int32_t delegateResult = getDelegate(g_context, hdt_load_assembly_and_get_function_pointer,
                                               reinterpret_cast<void**>(&g_loadMethod));
    if (delegateResult < 0 || !g_loadMethod)
    {
        SetError(L"hostfxr_get_runtime_delegate failed to resolve assembly loader.");
        auto close = reinterpret_cast<close_fn>(GetProcAddress(g_hostfxr, "hostfxr_close"));
        if (close) close(g_context);
        g_context = nullptr;
        FreeLibrary(g_hostfxr); g_hostfxr = nullptr;
        return delegateResult ? delegateResult : -7;
    }

    g_initialized = true;
    g_lastError.clear();
    return 0;
}

extern "C" void XWeManagedRuntimeShutdown(void)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_context && g_hostfxr)
    {
        // CoreCLR is process-wide; hostfxr_close releases this host context.
        // It does not unload the CLR, which is intentionally not supported.
        auto close = reinterpret_cast<close_fn>(GetProcAddress(g_hostfxr, "hostfxr_close"));
        if (close) close(g_context);
    }
    g_context = nullptr;
    g_loadMethod = nullptr;
    g_initialized = false;
    if (g_hostfxr) FreeLibrary(g_hostfxr);
    g_hostfxr = nullptr;
}

extern "C" int32_t XWeManagedRuntimeGetFunctionPointer(
    const wchar_t* assemblyPath, const wchar_t* typeName, const wchar_t* methodName,
    const wchar_t* delegateTypeName, void** functionPointer)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (functionPointer) *functionPointer = nullptr;
    if (!g_initialized || !g_loadMethod)
    {
        SetError(L"Managed runtime is not initialized.");
        return -10;
    }
    if (!assemblyPath || !typeName || !methodName || !delegateTypeName || !functionPointer)
    {
        SetError(L"One or more function-pointer arguments are null.");
        return -11;
    }
    if (!std::filesystem::exists(assemblyPath))
    {
        SetError(L"Managed assembly path does not exist.");
        return -12;
    }

    // hostfxr's load_assembly_and_get_function_pointer accepts the delegate's
    // assembly-qualified name for ordinary static methods.
    const int32_t result = g_loadMethod(assemblyPath, typeName, methodName,
                                        delegateTypeName, nullptr, functionPointer);
    if (result < 0 || !*functionPointer)
    {
        SetError(L"hostfxr could not bind the requested managed method/delegate.");
        return result ? result : -13;
    }
    g_lastError.clear();
    return 0;
}

extern "C" const wchar_t* XWeManagedRuntimeGetLastError(void)
{
    return g_lastError.c_str();
}

extern "C" int32_t XWeManagedRuntimeIsInitialized(void)
{
    return g_initialized ? 1 : 0;
}
