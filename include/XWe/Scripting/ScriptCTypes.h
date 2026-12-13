#pragma once
#include "XWe/Scripting/ScriptCABI.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int8_t xwe_cchar; typedef uint8_t xwe_cuchar;
typedef int16_t xwe_cshort; typedef uint16_t xwe_cushort;
typedef int32_t xwe_cint; typedef uint32_t xwe_cuint;
typedef int64_t xwe_clonglong; typedef uint64_t xwe_culonglong;
typedef float xwe_cfloat; typedef double xwe_cdouble;
typedef intptr_t xwe_cintptr; typedef uintptr_t xwe_cuintptr;
typedef uint8_t xwe_cbool;
typedef struct xwe_carry { uint8_t value; } xwe_carry;
typedef struct xwe_cvec2 { float x,y; } xwe_cvec2;
typedef struct xwe_cvec3 { float x,y,z; } xwe_cvec3;
typedef struct xwe_cvec4 { float x,y,z,w; } xwe_cvec4;
typedef struct xwe_cbytes { const uint8_t* data; size_t size; } xwe_cbytes;
typedef struct xwe_cstring { const char* data; size_t size; } xwe_cstring;
#ifdef __cplusplus
}
#endif
