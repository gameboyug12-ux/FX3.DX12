#pragma once

#include <Windows.h>
#include "XWe/ModuleApi.h"

// C ABI used by the PySide6 editor to host the D3D12 swap chain in a Qt HWND.
// The caller owns the HWND; the viewport API owns only its D3D12 resources.
extern "C" XWE_DX_API void* __cdecl XWeEditorViewportCreate(
    HWND window, unsigned int width, unsigned int height, int enable_debug,
    char* error_buffer, unsigned int error_capacity) noexcept;
extern "C" XWE_DX_API int __cdecl XWeEditorViewportRender(
    void* handle, char* error_buffer, unsigned int error_capacity) noexcept;
extern "C" XWE_DX_API int __cdecl XWeEditorViewportResize(
    void* handle, unsigned int width, unsigned int height,
    char* error_buffer, unsigned int error_capacity) noexcept;
extern "C" XWE_DX_API void __cdecl XWeEditorViewportDestroy(void* handle) noexcept;
