#include "XWe/SDK/CApi.h"
#include "XWe/SDK/EngineSDK.hpp"

#include <algorithm>
#include <cstring>
#include <new>
#include <string>
#include <vector>
#include <Windows.h>

struct XweSdkHandle
{
    XWe::SDK::EngineSDK sdk;
};

namespace
{
void CopyUtf8(const std::string& value, char* output, size_t capacity)
{
    if (!output || capacity == 0) return;
    const size_t count = (std::min)(value.size(), capacity - 1);
    std::memcpy(output, value.data(), count);
    output[count] = '\0';
}

bool Utf8ToWide(const char* input, std::wstring& output)
{
    if (!input || input[0] == '\0') return false;
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input, -1, nullptr, 0);
    if (required <= 0) return false;
    output.resize(static_cast<size_t>(required));
    const int written = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input, -1,
        output.data(), required);
    if (written <= 0) return false;
    output.resize(static_cast<size_t>(written - 1));
    return true;
}
}

extern "C"
{
uint32_t XWE_C_CALL xwe_sdk_get_abi_version(void)
{
    return XWe::SDK::ModuleAbiVersion;
}

XweSdkHandle* XWE_C_CALL xwe_sdk_create(void)
{
    try { return new XweSdkHandle(); }
    catch (...) { return nullptr; }
}

void XWE_C_CALL xwe_sdk_destroy(XweSdkHandle* handle)
{
    try { delete handle; }
    catch (...) {}
}

XweSdkStatus XWE_C_CALL xwe_sdk_load_module(
    XweSdkHandle* handle, const char* utf8_path, char* error_utf8, size_t error_capacity)
{
    if (error_utf8 && error_capacity) error_utf8[0] = '\0';
    if (!handle || !utf8_path) return XWE_SDK_STATUS_INVALID_ARGUMENT;
    try
    {
        std::wstring path;
        if (!Utf8ToWide(utf8_path, path))
        {
            CopyUtf8("Path is not valid UTF-8 or is empty.", error_utf8, error_capacity);
            return XWE_SDK_STATUS_INVALID_ARGUMENT;
        }
        const auto result = handle->sdk.LoadModule(path);
        if (!result.success)
        {
            CopyUtf8(result.error, error_utf8, error_capacity);
            return result.error.find("ABI") != std::string::npos
                ? XWE_SDK_STATUS_INCOMPATIBLE_ABI : XWE_SDK_STATUS_MODULE_FAILURE;
        }
        return XWE_SDK_STATUS_OK;
    }
    catch (...) { CopyUtf8("Unhandled native exception.", error_utf8, error_capacity); return XWE_SDK_STATUS_INTERNAL_ERROR; }
}

XweSdkStatus XWE_C_CALL xwe_sdk_unload_module(
    XweSdkHandle* handle, const char* utf8_module_name, char* error_utf8, size_t error_capacity)
{
    if (error_utf8 && error_capacity) error_utf8[0] = '\0';
    if (!handle || !utf8_module_name || utf8_module_name[0] == '\0')
        return XWE_SDK_STATUS_INVALID_ARGUMENT;
    try
    {
        std::string error;
        if (!handle->sdk.UnloadModule(utf8_module_name, error))
        {
            CopyUtf8(error, error_utf8, error_capacity);
            return XWE_SDK_STATUS_NOT_FOUND;
        }
        return XWE_SDK_STATUS_OK;
    }
    catch (...) { CopyUtf8("Unhandled native exception.", error_utf8, error_capacity); return XWE_SDK_STATUS_INTERNAL_ERROR; }
}

void XWE_C_CALL xwe_sdk_unload_all(XweSdkHandle* handle)
{
    if (!handle) return;
    try { handle->sdk.UnloadAll(); } catch (...) {}
}

size_t XWE_C_CALL xwe_sdk_loaded_module_count(XweSdkHandle* handle)
{
    if (!handle) return 0;
    try { return handle->sdk.LoadedModules().size(); }
    catch (...) { return 0; }
}

size_t XWE_C_CALL xwe_sdk_get_loaded_module_name(
    XweSdkHandle* handle, size_t index, char* buffer, size_t capacity)
{
    if (buffer && capacity) buffer[0] = '\0';
    if (!handle) return 0;
    try
    {
        const auto names = handle->sdk.LoadedModules();
        if (index >= names.size()) return 0;
        const auto& name = names[index];
        if (buffer && capacity) CopyUtf8(name, buffer, capacity);
        return name.size() + 1;
    }
    catch (...) { return 0; }
}

void* XWE_C_CALL xwe_sdk_query_service(XweSdkHandle* handle, const char* utf8_service_id)
{
    if (!handle || !utf8_service_id) return nullptr;
    try { return handle->sdk.QueryService(utf8_service_id); }
    catch (...) { return nullptr; }
}

XweSdkStatus XWE_C_CALL xwe_sdk_register_service(
    XweSdkHandle* handle, const char* utf8_service_id, void* service)
{
    if (!handle || !utf8_service_id || utf8_service_id[0] == '\0' || !service)
        return XWE_SDK_STATUS_INVALID_ARGUMENT;
    try { return handle->sdk.RegisterService(utf8_service_id, service)
        ? XWE_SDK_STATUS_OK : XWE_SDK_STATUS_MODULE_FAILURE; }
    catch (...) { return XWE_SDK_STATUS_INTERNAL_ERROR; }
}

void XWE_C_CALL xwe_sdk_unregister_service(
    XweSdkHandle* handle, const char* utf8_service_id, void* service)
{
    if (!handle || !utf8_service_id || !service) return;
    try { handle->sdk.UnregisterService(utf8_service_id, service); }
    catch (...) {}
}
}
