#include "XWe/CommonOSABI.h"
#include "XWe/HAL.h"
#include <new>
#include <cstring>
#include <cstdlib>
#if defined(_WIN32)
# include <malloc.h>
#endif
#if defined(_WIN32)
# include <windows.h>
#else
# include <unistd.h>
#endif
namespace {
void* Alloc(size_t n,size_t a){if(!n)n=1;if(a<alignof(void*))a=alignof(void*);if((a&(a-1))!=0)return nullptr;
#if defined(_WIN32)
 return _aligned_malloc(n,a);
#else
 void*p=nullptr;return posix_memalign(&p,a,n)==0?p:nullptr;
#endif
}
void Free(void*p,size_t){
#if defined(_WIN32)
 _aligned_free(p);
#else
 free(p);
#endif
}
uint32_t Cpu(){
#if defined(_WIN32)
 SYSTEM_INFO s{};GetSystemInfo(&s);return s.dwNumberOfProcessors;
#else
 long n=sysconf(_SC_NPROCESSORS_ONLN);return n>0?static_cast<uint32_t>(n):1;
#endif
}
uint64_t Page(){
#if defined(_WIN32)
 SYSTEM_INFO s{};GetSystemInfo(&s);return s.dwPageSize;
#else
 long n=sysconf(_SC_PAGESIZE);return n>0?static_cast<uint64_t>(n):4096;
#endif
}
}
extern "C" XWE_OS_ABI_API uint32_t XWeOSGetAbiVersion(){return XWE_OS_ABI_VERSION;}
extern "C" XWE_OS_ABI_API int32_t XWeOSGetApi(uint32_t v,XWeOSApi*out){
 if(v!=XWE_OS_ABI_VERSION||!out||out->struct_size<sizeof(XWeOSApi))return 0;
 XWeOSApi a{};a.struct_size=sizeof(a);a.abi_version=XWE_OS_ABI_VERSION;
 a.allocate=&Alloc;a.deallocate=&Free;a.monotonic_time_ns=&XWeHALMonotonicTimeNs;
 a.sleep_ms=&XWeHALSleepMs;a.file_exists_utf8=&XWeHALFileExists;
 a.load_module_utf8=&XWeHALLoadModule;a.get_symbol=&XWeHALGetSymbol;
 a.unload_module=&XWeHALUnloadModule;a.logical_cpu_count=&Cpu;a.page_size=&Page;
 *out=a;return 1;
}
