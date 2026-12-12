#pragma once
// Header-only C++ standard-library adapter over the stable XWe Common OS C ABI.
// No platform headers are exposed to consumers.
#include "XWe/CommonOSABI.h"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>
#include <thread>
#include <type_traits>

namespace XWe::OS {
inline const XWeOSApi& Api() {
    static const XWeOSApi api = [] {
        XWeOSApi a{}; a.struct_size = sizeof(a);
        if (!XWeOSGetApi(XWE_OS_ABI_VERSION, &a))
            throw std::runtime_error("XWe OS ABI v1 unavailable");
        return a;
    }();
    return api;
}
class Module {
    void* handle_{};
public:
    Module() = default;
    explicit Module(const char* utf8) : handle_(Api().load_module_utf8 ? Api().load_module_utf8(utf8) : nullptr) {}
    ~Module(){ reset(); }
    Module(const Module&)=delete; Module& operator=(const Module&)=delete;
    Module(Module&& o) noexcept : handle_(std::exchange(o.handle_,nullptr)) {}
    Module& operator=(Module&& o) noexcept { if(this!=&o){reset();handle_=std::exchange(o.handle_,nullptr);}return *this; }
    void reset() noexcept { if(handle_&&Api().unload_module)Api().unload_module(handle_);handle_=nullptr; }
    void* get() const noexcept{return handle_;}
    explicit operator bool()const noexcept{return handle_!=nullptr;}
    void* symbol(const char* name)const noexcept{return handle_&&Api().get_symbol?Api().get_symbol(handle_,name):nullptr;}
};
template<class T> class Allocator {
public:
 using value_type=T;
 Allocator() noexcept=default;
 template<class U> Allocator(const Allocator<U>&) noexcept {}
 T* allocate(std::size_t n) {
  if(n>static_cast<std::size_t>(-1)/sizeof(T))throw std::bad_alloc();
  void* p=Api().allocate(n*sizeof(T),alignof(T));if(!p)throw std::bad_alloc();return static_cast<T*>(p);
 }
 void deallocate(T* p,std::size_t) noexcept {Api().deallocate(p,alignof(T));}
 template<class U> bool operator==(const Allocator<U>&)const noexcept{return true;}
 template<class U> bool operator!=(const Allocator<U>&)const noexcept{return false;}
};
struct MonotonicClock {
 using rep=std::chrono::nanoseconds::rep; using period=std::nano;
 using duration=std::chrono::nanoseconds; using time_point=std::chrono::time_point<MonotonicClock>;
 static constexpr bool is_steady=true;
 static time_point now() noexcept { return time_point(duration(static_cast<rep>(Api().monotonic_time_ns()))); }
};
inline void SleepFor(std::chrono::milliseconds d){if(d.count()>0)Api().sleep_ms(static_cast<std::uint32_t>(d.count()));}
inline std::uint32_t HardwareConcurrency() noexcept{return Api().logical_cpu_count();}
inline std::uint64_t PageSize() noexcept{return Api().page_size();}
inline bool FileExistsUtf8(const char* p) noexcept{return p&&Api().file_exists_utf8(p)!=0;}
} // namespace XWe::OS
