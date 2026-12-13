#pragma once
/*
 * XWe public C ABI export/import helpers.
 * Define XWE_ABI_STATIC for consumers of static archives.
 * Define XWE_ABI_BUILD in the module that implements the exported ABI.
 * Public headers may expose declarations with XWE_C_ABI; use XWE_ABI_EXPORT
 * on declarations inside an existing extern-C block.
 */
#if defined(_WIN32)
#  if defined(XWE_ABI_STATIC)
#    define XWE_ABI_EXPORT
#  elif defined(XWE_ABI_BUILD)
#    define XWE_ABI_EXPORT __declspec(dllexport)
#  else
#    define XWE_ABI_EXPORT __declspec(dllimport)
#  endif
#else
#  if defined(__GNUC__) || defined(__clang__)
#    define XWE_ABI_EXPORT __attribute__((visibility("default")))
#  else
#    define XWE_ABI_EXPORT
#  endif
#endif

#ifdef __cplusplus
#  define EXTERN_C extern "C"
#else
#  define EXTERN_C extern
#endif

#define XWE_C_ABI EXTERN_C XWE_ABI_EXPORT
