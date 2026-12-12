#pragma once

#include <stdint.h>

#if defined(XWE_MANAGED_RUNTIME_BUILD)
#  define XWE_MANAGED_API __declspec(dllexport)
#else
#  define XWE_MANAGED_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Hosts the installed .NET CoreCLR using hostfxr. The runtime configuration
// must describe the framework-dependent managed app/runtime to load.
XWE_MANAGED_API int32_t XWeManagedRuntimeInitialize(const wchar_t* runtimeConfigPath);
XWE_MANAGED_API void XWeManagedRuntimeShutdown(void);

// Resolves a managed method to an unmanaged-callable function pointer.
// delegateTypeName must be an assembly-qualified delegate type compatible
// with the target method (e.g. "XWe.Sample.NativeEntry, SampleAssembly").
XWE_MANAGED_API int32_t XWeManagedRuntimeGetFunctionPointer(
    const wchar_t* assemblyPath,
    const wchar_t* typeName,
    const wchar_t* methodName,
    const wchar_t* delegateTypeName,
    void** functionPointer);

XWE_MANAGED_API const wchar_t* XWeManagedRuntimeGetLastError(void);
XWE_MANAGED_API int32_t XWeManagedRuntimeIsInitialized(void);

#ifdef __cplusplus
}
#endif
