#pragma once
/*
 * XWe Editor C ABI umbrella.
 * Pure C-compatible declarations only: no C++ classes, templates, references,
 * overloads, bool, enums, or opaque typed handles. Handles are void* and
 * scalar values use fixed-width C integer types.
 *
 * ABI note: functions are declared only where their stable signatures are
 * represented in the editor ABI contract. Do not cast these declarations to
 * implementation exports with different signatures.
 */
#include <stdint.h>

#if defined(_WIN32)
# if defined(XWE_EDITOR_CABI_EXPORTS)
#  define XWE_EDITOR_API __declspec(dllexport)
# elif defined(XWE_EDITOR_CABI_IMPORTS)
#  define XWE_EDITOR_API __declspec(dllimport)
# else
#  define XWE_EDITOR_API
# endif
# define XWE_EDITOR_CALL __cdecl
#else
# define XWE_EDITOR_API __attribute__((visibility("default")))
# define XWE_EDITOR_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void* XWE_EDITOR_HANDLE;
typedef void* XWE_EDITOR_CONTEXT;
typedef void* XWE_EDITOR_VIEWPORT;
typedef void* XWE_EDITOR_ASSET_HANDLE;
typedef void* XWE_EDITOR_SCENE_HANDLE;
typedef void* XWE_EDITOR_PLUGIN_HANDLE;

typedef int32_t XWE_EDITOR_RESULT;
typedef uint32_t XWE_EDITOR_U32;
typedef int32_t XWE_EDITOR_I32;
typedef uint64_t XWE_EDITOR_U64;
typedef float XWE_EDITOR_F32;
typedef double XWE_EDITOR_F64;
typedef uint8_t XWE_EDITOR_U8;

/* Generic editor lifecycle/context ABI */
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorCreate(const void* create_desc, XWE_EDITOR_CONTEXT* out_context);
XWE_EDITOR_API void XWE_EDITOR_CALL
XWeEditorDestroy(XWE_EDITOR_CONTEXT context);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorTick(XWE_EDITOR_CONTEXT context, XWE_EDITOR_F64 delta_seconds);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorGetVersion(XWE_EDITOR_U32* out_major, XWE_EDITOR_U32* out_minor,
                    XWE_EDITOR_U32* out_patch);

/* Viewport */
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorViewportCreate(XWE_EDITOR_CONTEXT context, const void* desc,
                        XWE_EDITOR_VIEWPORT* out_viewport);
XWE_EDITOR_API void XWE_EDITOR_CALL
XWeEditorViewportDestroy(XWE_EDITOR_VIEWPORT viewport);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorViewportResize(XWE_EDITOR_VIEWPORT viewport, XWE_EDITOR_U32 width,
                       XWE_EDITOR_U32 height);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorViewportRender(XWE_EDITOR_VIEWPORT viewport);

/* Scene/document operations */
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorSceneCreate(XWE_EDITOR_CONTEXT context, XWE_EDITOR_SCENE_HANDLE* out_scene);
XWE_EDITOR_API void XWE_EDITOR_CALL
XWeEditorSceneDestroy(XWE_EDITOR_SCENE_HANDLE scene);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorSceneLoad(XWE_EDITOR_CONTEXT context, const char* utf8_path,
                  XWE_EDITOR_SCENE_HANDLE* out_scene);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorSceneSave(XWE_EDITOR_SCENE_HANDLE scene, const char* utf8_path);

/* Asset browser/import */
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorAssetImport(XWE_EDITOR_CONTEXT context, const char* utf8_path,
                    XWE_EDITOR_ASSET_HANDLE* out_asset);
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorAssetGetPath(XWE_EDITOR_ASSET_HANDLE asset, char* buffer,
                      XWE_EDITOR_U32 buffer_capacity, XWE_EDITOR_U32* out_required);

/* Plugin integration */
XWE_EDITOR_API XWE_EDITOR_RESULT XWE_EDITOR_CALL
XWeEditorPluginRegister(XWE_EDITOR_CONTEXT context, const char* utf8_name,
                       const void* plugin_api, XWE_EDITOR_PLUGIN_HANDLE* out_plugin);
XWE_EDITOR_API void XWE_EDITOR_CALL
XWeEditorPluginUnregister(XWE_EDITOR_PLUGIN_HANDLE plugin);

#ifdef __cplusplus
}
#endif

#undef XWE_EDITOR_API
#undef XWE_EDITOR_CALL
