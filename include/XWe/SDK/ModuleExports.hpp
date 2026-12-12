#pragma once
#include "XWe/SDK/EngineSDK.hpp"

// Define the module's descriptor and concrete class before invoking this macro.
// Example:
//   static const XWe::SDK::ModuleDescriptor g_XWeModuleDescriptor{1,"sample","1.0","build"};
//   XWE_EXPORT_ENGINE_MODULE(SampleModule, g_XWeModuleDescriptor)
#if defined(_WIN32)
#  define XWE_MODULE_EXPORT __declspec(dllexport)
#else
#  define XWE_MODULE_EXPORT
#endif

#define XWE_EXPORT_ENGINE_MODULE(ModuleType, DescriptorObject) \
    extern "C" XWE_MODULE_EXPORT const ::XWe::SDK::ModuleDescriptor* XWeGetModuleDescriptor() \
    { return &(DescriptorObject); } \
    extern "C" XWE_MODULE_EXPORT ::XWe::SDK::IEngineModule* XWeCreateModule() \
    { return new ModuleType(); } \
    extern "C" XWE_MODULE_EXPORT void XWeDestroyModule(::XWe::SDK::IEngineModule* module) \
    { delete module; }
