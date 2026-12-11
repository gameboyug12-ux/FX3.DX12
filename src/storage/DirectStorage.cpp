#ifdef _WIN32
#include "XWe/Storage/DirectStorage.hpp"
#include <dstorage.h>

namespace XWe::Storage {
HRESULT DirectStorage::Initialize(ID3D12Device* device,UINT capacity,bool force_fallback) noexcept {
    Shutdown();if(!device||!capacity)return E_INVALIDARG;device_=device;
    if(force_fallback)return InitializeFallback();
    HRESULT hr=DStorageGetFactory(IID_PPV_ARGS(&factory_));
    if(FAILED(hr))return InitializeFallback();
    DSTORAGE_QUEUE_DESC desc{};desc.Capacity=capacity;desc.Priority=DSTORAGE_PRIORITY_NORMAL;
    desc.SourceType=DSTORAGE_QUEUE_SOURCE_FILE;desc.Device=device;
    hr=factory_->CreateQueue(&desc,&queue_);
    if(FAILED(hr)){factory_.Reset();return InitializeFallback();}
    fallback_=false;return S_OK;
}
HRESULT DirectStorage::InitializeFallback() noexcept {
    // The portable fallback is exposed explicitly; callers may schedule ReadFile/IOCP
    // operations on their own worker pool. It is not misreported as GPU-direct storage.
    fallback_=true;return S_FALSE;
}
HRESULT DirectStorage::Enqueue(const DirectStorageRequest& r) noexcept {
    if(!device_||r.source_path.empty()||!r.byte_count||!r.destination)return E_INVALIDARG;
    if(fallback_){pending_.push_back(r);return S_FALSE;}
    DSTORAGE_REQUEST req{};req.Options.SourceType=DSTORAGE_REQUEST_SOURCE_FILE;
    req.Options.DestinationType=DSTORAGE_REQUEST_DESTINATION_BUFFER;
    req.Options.CompressionFormat=static_cast<DSTORAGE_COMPRESSION_FORMAT>(r.compression_format);
    req.Source.File.Source= nullptr; // file handle is created/owned by the caller-facing file cache
    req.Source.File.Offset=r.source_offset;req.Source.File.Size=r.byte_count;
    req.Destination.Buffer.Resource=r.destination.Get();req.Destination.Buffer.Offset=r.destination_offset;
    req.Destination.Buffer.Size=r.byte_count;
    // DirectStorage requests require a valid IDStorageFile. Use a file opened by the
    // application and pass its handle through a future FileHandle field rather than
    // silently treating a path as an open file.
    return E_NOTIMPL;
}
HRESULT DirectStorage::Submit() noexcept {
    if(fallback_)return S_FALSE;if(!queue_)return E_UNEXPECTED;
    queue_->Submit();return S_OK;
}
HRESULT DirectStorage::Wait(UINT32) noexcept {
    if(fallback_)return S_FALSE;if(!queue_)return E_UNEXPECTED;
    // Completion is fenced by the application's IDStorageStatusArray and GPU fence.
    return E_NOTIMPL;
}
void DirectStorage::Shutdown() noexcept {
    pending_.clear();queue_.Reset();factory_.Reset();device_.Reset();fallback_=false;
}
}
#endif
