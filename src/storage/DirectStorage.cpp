#ifdef _WIN32
#include "XWe/Storage/DirectStorage.hpp"
#include <d3d12.h>
#include <algorithm>
#include <vector>
#include <cstring>

namespace XWe::Storage {
HRESULT DirectStorage::Initialize(ID3D12Device* device, UINT, bool) noexcept {
    Shutdown();
    if (!device) return E_INVALIDARG;
    device_ = device;
    return S_OK;
}

HRESULT DirectStorage::Enqueue(const DirectStorageRequest& r) noexcept {
    if (!device_ || r.source_path.empty() || !r.byte_count || !r.destination)
        return E_INVALIDARG;

    const D3D12_RESOURCE_DESC desc = r.destination->GetDesc();
    if (desc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER ||
        r.destination_offset > desc.Width ||
        r.byte_count > desc.Width - r.destination_offset)
        return E_INVALIDARG;

    HANDLE file = CreateFileW(r.source_path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return HRESULT_FROM_WIN32(GetLastError());

    LARGE_INTEGER offset{};
    offset.QuadPart = static_cast<LONGLONG>(r.source_offset);
    if (!SetFilePointerEx(file, offset, nullptr, FILE_BEGIN)) {
        const HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
        CloseHandle(file);
        return hr;
    }

    std::vector<std::uint8_t> bytes;
    try { bytes.resize(r.byte_count); }
    catch (...) { CloseHandle(file); return E_OUTOFMEMORY; }

    DWORD total = 0;
    while (total < r.byte_count) {
        DWORD got = 0;
        const DWORD chunk = std::min<DWORD>(r.byte_count - total, 1u << 20);
        if (!ReadFile(file, bytes.data() + total, chunk, &got, nullptr)) {
            const HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
            CloseHandle(file);
            return hr;
        }
        if (got == 0) { CloseHandle(file); return HRESULT_FROM_WIN32(ERROR_HANDLE_EOF); }
        total += got;
    }
    CloseHandle(file);

    void* mapped = nullptr;
    D3D12_RANGE readRange{0, 0};
    HRESULT hr = r.destination->Map(0, &readRange, &mapped);
    if (FAILED(hr)) return hr; // destination must be CPU-mappable (UPLOAD/READBACK heap)
    std::memcpy(static_cast<std::uint8_t*>(mapped) + r.destination_offset,
                bytes.data(), bytes.size());
    D3D12_RANGE written{static_cast<SIZE_T>(r.destination_offset),
                        static_cast<SIZE_T>(r.destination_offset + r.byte_count)};
    r.destination->Unmap(0, &written);
    return S_OK;
}

HRESULT DirectStorage::Submit() noexcept { return device_ ? S_OK : E_UNEXPECTED; }
HRESULT DirectStorage::Wait(UINT32) noexcept { return device_ ? S_OK : E_UNEXPECTED; }
void DirectStorage::Shutdown() noexcept { device_.Reset(); }
}
#endif
