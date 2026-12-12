#pragma once
#ifdef _WIN32
#include <Windows.h>
#include <wrl/client.h>
#include <string>
#include <cstdint>

struct ID3D12Device;
struct ID3D12Resource;

namespace XWe::Storage {
// Compatibility facade retaining its historic name; implementation is Win32 ReadFile.
struct DirectStorageRequest final {
    std::wstring source_path;
    std::uint64_t source_offset=0;
    std::uint32_t byte_count=0;
    Microsoft::WRL::ComPtr<ID3D12Resource> destination;
    std::uint64_t destination_offset=0;
    std::uint32_t compression_format=0; // ignored by Win32 backend
};
class DirectStorage final {
public:
    HRESULT Initialize(ID3D12Device* device, UINT capacity=128, bool force_fallback=true) noexcept;
    HRESULT Enqueue(const DirectStorageRequest& request) noexcept;
    HRESULT Submit() noexcept;
    HRESULT Wait(UINT32 timeout_ms=INFINITE) noexcept;
    void Shutdown() noexcept;
    [[nodiscard]] bool IsAvailable() const noexcept { return device_ != nullptr; }
    [[nodiscard]] bool UsesFallback() const noexcept { return true; }
private:
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
};
} // namespace XWe::Storage
#endif
