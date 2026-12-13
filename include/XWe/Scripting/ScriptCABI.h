#pragma once
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
 #if defined(XWE_SCRIPT_C_ABI_BUILD)
  #define XWE_SCRIPT_C_API __declspec(dllexport)
 #else
  #define XWE_SCRIPT_C_API __declspec(dllimport)
 #endif
#else
 #define XWE_SCRIPT_C_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct xwe_script_context xwe_script_context;
typedef enum xwe_script_value_type { XWE_SCRIPT_NIL=0, XWE_SCRIPT_BOOL=1, XWE_SCRIPT_INT64=2, XWE_SCRIPT_DOUBLE=3, XWE_SCRIPT_STRING=4 } xwe_script_value_type;
typedef struct xwe_script_value { xwe_script_value_type type; int boolean_value; int64_t int64_value; double double_value; const char* string_data; size_t string_size; } xwe_script_value;
typedef int (*xwe_script_native_fn)(void* user_data,const xwe_script_value* args,size_t arg_count,xwe_script_value* out_value);
typedef struct xwe_script_buffer { uint8_t* data; size_t size; } xwe_script_buffer;
XWE_SCRIPT_C_API xwe_script_context* xwe_script_create(void);
XWE_SCRIPT_C_API void xwe_script_destroy(xwe_script_context*);
XWE_SCRIPT_C_API int xwe_script_register_native(xwe_script_context*,const char* name,xwe_script_native_fn,void* user_data);
XWE_SCRIPT_C_API int xwe_script_compile_lua_subset(xwe_script_context*,const char* source,size_t source_size,xwe_script_buffer* out_bytecode,char* error,size_t error_capacity);
XWE_SCRIPT_C_API int xwe_script_execute_xwb(xwe_script_context*,const uint8_t* bytecode,size_t bytecode_size,xwe_script_value* out_value,char* error,size_t error_capacity);\nXWE_SCRIPT_C_API int xwe_script_interpret_lua_subset(xwe_script_context*,const char* source,size_t source_size,xwe_script_value* out_value,char* error,size_t error_capacity);
XWE_SCRIPT_C_API void xwe_script_buffer_free(xwe_script_buffer*);
#ifdef __cplusplus
}
#endif
