#ifdef _WIN32
#include "XWe/Storage/DirectStorage.hpp"
#include <d3d12.h>
#include <cstring>
#include <vector>
#include <limits>

namespace XWe::Storage {
HRESULT DirectStorage::Initialize(ID3D12Device* device, UINT capacity, bool force_fallback) noexcept {
    (void)capacity;
    (void)force_fallback;
    Shutdown();
    if (!device) return E_INVALIDARG;
    device_ = device;
    return S_OK;
}

HRESULT DirectStorage::Enqueue(const DirectStorageRequest& request) noexcept {
    if (!device_ || request.source_path.empty() || request.byte_count == 0 || !request.destination)
        return E_INVALIDARG;

    HANDLE file = CreateFileW(request.source_path.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
    if (file == INVALID_HANDLE_VALUE) return HRESULT_FROM_WIN32(GetLastError());

    OVERLAPPED overlapped{};
    overlapped.Offset = static_cast<DWORD>(request.source_offset & 0xffffffffull);
    overlapped.OffsetHigh = static_cast<DWORD>(request.source_offset >> 32);
    overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!overlapped.hEvent) {
        const HRESULT hr = HRESULT_FROM_WIN32(GetLastError());
        CloseHandle(file);
        return hr;
    }

    std::vector<std::uint8_t> bytes;
    try { bytes.resize(request.byte_count); }
    catch (...) {
        CloseHandle(overlapped.hEvent);
        CloseHandle(file);
        return E_OUTOFMEMORY;
    }

    DWORD bytesRead = 0;
    BOOL readOk = ReadFile(file, bytes.data(), request.byte_count, &bytesRead, &overlapped);
    if (!readOk && GetLastError() == ERROR_IO_PENDING) {
        const DWORD waitResult = WaitForSingleObject(overlapped.hEvent, INFINITE);
        if (waitResult == WAIT_OBJECT_0)
            readOk = GetOverlappedResult(file, &overlapped, &bytesRead, FALSE);
        else
            SetLastError(waitResult == WAIT_FAILED ? GetLastError() : ERROR_GEN_FAILURE);
    }

    HRESULT result = S_OK;
    if (!readOk) result = HRESULT_FROM_WIN32(GetLastError());
    else if (bytesRead != request.byte_count) result = HRESULT_FROM_WIN32(ERROR_HANDLE_EOF);

    CloseHandle(overlapped.hEvent);
    CloseHandle(file);
    if (FAILED(result)) return result;

    const D3D12_RESOURCE_DESC destDesc = request.destination->GetDesc();
    if (destDesc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER ||
        request.destination_offset > destDesc.Width ||
        request.byte_count > destDesc.Width - request.destination_offset ||
        request.destination_offset > (std::numeric_limits<SIZE_T>::max)() ||
        request.byte_count > (std::numeric_limits<SIZE_T>::max)() - static_cast<SIZE_T>(request.destination_offset))
        return E_INVALIDARG;

    D3D12_HEAP_PROPERTIES heapProperties{};
    D3D12_HEAP_FLAGS heapFlags{};
    result = request.destination->GetHeapProperties(&heapProperties, &heapFlags);
    if (FAILED(result)) return result;
    // This synchronous CPU-copy fallback can only write upload-heap resources.
    // Default heaps require a command-list copy path; readback heaps are CPU read-only.
    if (heapProperties.Type != D3D12_HEAP_TYPE_UPLOAD) return E_INVALIDARG;

    void* mapped = nullptr;
    D3D12_RANGE readRange{0, 0};
    result = request.destination->Map(0, &readRange, &mapped);
    if (FAILED(result)) return result;

    std::memcpy(static_cast<std::uint8_t*>(mapped) + request.destination_offset,
        bytes.data(), request.byte_count);
    D3D12_RANGE writtenRange{static_cast<SIZE_T>(request.destination_offset),
        static_cast<SIZE_T>(request.destination_offset + request.byte_count)};
    request.destination->Unmap(0, &writtenRange);
    return S_OK;
}

HRESULT DirectStorage::Submit() noexcept {
    return device_ ? S_OK : E_UNEXPECTED;
}

HRESULT DirectStorage::Wait(UINT32 timeout_ms) noexcept {
    (void)timeout_ms;
    return device_ ? S_OK : E_UNEXPECTED;
}

void DirectStorage::Shutdown() noexcept {
    device_.Reset();
}
} // namespace XWe::Storage
#endif
