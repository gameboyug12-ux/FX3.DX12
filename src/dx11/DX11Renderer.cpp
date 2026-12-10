#include "XWe/DX/DX11/DX11Renderer.hpp"
#if defined(_WIN32)
#include <algorithm>

namespace XWe::DX::DX11 {
DX11Renderer::~DX11Renderer() { Shutdown(); }

HRESULT DX11Renderer::Initialize(HWND hwnd, uint32_t width, uint32_t height, bool debug) noexcept {
    if (!hwnd || !width || !height) return E_INVALIDARG;
    Shutdown();
    hwnd_=hwnd; width_=width; height_=height;
    UINT flags = debug ? D3D11_CREATE_DEVICE_DEBUG : 0;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0,
                                        D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL obtained{};
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount=2;
    sd.BufferDesc.Width=width; sd.BufferDesc.Height=height;
    sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator=60; sd.BufferDesc.RefreshRate.Denominator=1;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow=hwnd; sd.SampleDesc.Count=1;
    sd.Windowed=TRUE; sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;

    HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,flags,
        levels,static_cast<UINT>(sizeof(levels)/sizeof(levels[0])),D3D11_SDK_VERSION,
        &sd,&swapchain_,&device_,&obtained,&context_);
    if (hr==E_INVALIDARG) {
        const D3D_FEATURE_LEVEL fallback[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,
                                             D3D_FEATURE_LEVEL_10_0};
        hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,flags,
            fallback,static_cast<UINT>(sizeof(fallback)/sizeof(fallback[0])),D3D11_SDK_VERSION,
            &sd,&swapchain_,&device_,&obtained,&context_);
    }
    if (FAILED(hr)) {
        // WARP fallback keeps the renderer usable on headless/unsupported hardware.
        const D3D_FEATURE_LEVEL warp_levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,
                                               D3D_FEATURE_LEVEL_10_0};
        hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,flags,
            warp_levels,static_cast<UINT>(sizeof(warp_levels)/sizeof(warp_levels[0])),D3D11_SDK_VERSION,
            &sd,&swapchain_,&device_,&obtained,&context_);
    }
    if (FAILED(hr)) { Shutdown(); return hr; }
    return CreateTargets();
}

HRESULT DX11Renderer::CreateTargets() noexcept {
    if (!device_ || !swapchain_ || !width_ || !height_) return E_UNEXPECTED;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> back;
    HRESULT hr=swapchain_->GetBuffer(0,__uuidof(ID3D11Texture2D),
                                     reinterpret_cast<void**>(back.GetAddressOf()));
    if (FAILED(hr)) return hr;
    hr=device_->CreateRenderTargetView(back.Get(),nullptr,&rtv_);
    if (FAILED(hr)) return hr;

    D3D11_TEXTURE2D_DESC dd{};
    dd.Width=width_; dd.Height=height_; dd.MipLevels=1; dd.ArraySize=1;
    dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT; dd.SampleDesc.Count=1;
    dd.Usage=D3D11_USAGE_DEFAULT; dd.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    hr=device_->CreateTexture2D(&dd,nullptr,&depth_);
    if (FAILED(hr)) return hr;
    hr=device_->CreateDepthStencilView(depth_.Get(),nullptr,&dsv_);
    if (FAILED(hr)) return hr;

    D3D11_VIEWPORT vp{}; vp.Width=static_cast<float>(width_);
    vp.Height=static_cast<float>(height_); vp.MinDepth=0.0f; vp.MaxDepth=1.0f;
    context_->RSSetViewports(1,&vp);
    ID3D11RenderTargetView* targets[]={rtv_.Get()};
    context_->OMSetRenderTargets(1,targets,dsv_.Get());
    return S_OK;
}

void DX11Renderer::ReleaseTargets() noexcept {
    if (context_) context_->OMSetRenderTargets(0,nullptr,nullptr);
    dsv_.Reset(); depth_.Reset(); rtv_.Reset();
}

HRESULT DX11Renderer::Resize(uint32_t width,uint32_t height) noexcept {
    if (!swapchain_ || !context_ || !width || !height) return E_INVALIDARG;
    if (width==width_ && height==height_) return S_FALSE;
    context_->Flush(); ReleaseTargets();
    HRESULT hr=swapchain_->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0);
    if (FAILED(hr)) return hr;
    width_=width; height_=height;
    return CreateTargets();
}

HRESULT DX11Renderer::BeginFrame(float r,float g,float b,float a) noexcept {
    if (!IsInitialized()) return E_UNEXPECTED;
    ID3D11RenderTargetView* targets[]={rtv_.Get()};
    context_->OMSetRenderTargets(1,targets,dsv_.Get());
    const float color[]={r,g,b,a};
    context_->ClearRenderTargetView(rtv_.Get(),color);
    context_->ClearDepthStencilView(dsv_.Get(),D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1.0f,0);
    return S_OK;
}
HRESULT DX11Renderer::EndFrame(uint32_t sync) noexcept {
    if (!swapchain_) return E_UNEXPECTED;
    return swapchain_->Present(sync,0);
}
void DX11Renderer::Shutdown() noexcept {
    ReleaseTargets();
    if (context_) context_->ClearState();
    swapchain_.Reset(); context_.Reset(); device_.Reset();
    hwnd_=nullptr; width_=height_=0;
}
} // namespace XWe::DX::DX11
#endif
