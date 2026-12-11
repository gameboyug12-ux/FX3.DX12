#pragma once
#ifdef _WIN32
#include <Windows.h>
#include <dstorage.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <cstdint>

namespace XWe::Storage {

struct DirectStorageRequest final {
    std::wstring source_path;
    std::uint64_t source_offset=0;
    std::uint32_t byte_count=0;
    Microsoft::WRL::ComPtr<ID3D12Resource> destination;
    std::uint64_t destination_offset=0;
    std::uint32_t compression_format=DSTORAGE_COMPRESSION_FORMAT_NONE;
};

class DirectStorage final {
public:
    HRESULT Initialize(ID3D12Device* device, UINT capacity=128, bool force_fallback=false) noexcept;
    HRESULT Enqueue(const DirectStorageRequest& request) noexcept;
    HRESULT Submit() noexcept;
    HRESULT Wait(UINT32 timeout_ms=INFINITE) noexcept;
    void Shutdown() noexcept;
    [[nodiscard]] bool IsAvailable()const noexcept{return queue_!=nullptr;}
    [[nodiscard]] bool UsesFallback()const noexcept{return fallback_;}
    [[nodiscard]] IDStorageQueue* Queue()const noexcept{return queue_.Get();}
private:
    HRESULT InitializeFallback() noexcept;
    Microsoft::WRL::ComPtr<IDStorageFactory> factory_;
    Microsoft::WRL::ComPtr<IDStorageQueue> queue_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    std::vector<DirectStorageRequest> pending_;
    bool fallback_=false;
};

} // namespace XWe::Storage
#endif
