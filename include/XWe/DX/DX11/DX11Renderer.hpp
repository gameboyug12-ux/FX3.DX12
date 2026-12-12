#pragma once
#if defined(_WIN32)
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <cstdint>

namespace XWe::DX::DX11 {

/* D3D11 counterpart to the DX12 frame/context facilities:
   owns swapchain, backbuffer RTV, depth target, viewport and frame begin/end. */
class DX11Renderer {
public:
    DX11Renderer() noexcept = default;
    ~DX11Renderer();
    DX11Renderer(const DX11Renderer&) = delete;
    DX11Renderer& operator=(const DX11Renderer&) = delete;

    HRESULT Initialize(HWND hwnd, uint32_t width, uint32_t height,
                      bool enable_debug = false) noexcept;
    HRESULT Resize(uint32_t width, uint32_t height) noexcept;
    HRESULT BeginFrame(float r=0.08f, float g=0.10f, float b=0.14f, float a=1.0f) noexcept;
    HRESULT EndFrame(uint32_t sync_interval=1) noexcept;
    void Shutdown() noexcept;

    ID3D11Device* Device() const noexcept { return device_.Get(); }
    ID3D11DeviceContext* Context() const noexcept { return context_.Get(); }
    IDXGISwapChain* SwapChain() const noexcept { return swapchain_.Get(); }
    ID3D11RenderTargetView* BackBufferRTV() const noexcept { return rtv_.Get(); }
    ID3D11DepthStencilView* DepthDSV() const noexcept { return dsv_.Get(); }
    uint32_t Width() const noexcept { return width_; }
    uint32_t Height() const noexcept { return height_; }
    bool IsInitialized() const noexcept { return device_ && context_ && swapchain_ && rtv_; }

private:
    HRESULT CreateTargets() noexcept;
    void ReleaseTargets() noexcept;

    HWND hwnd_ = nullptr;
    uint32_t width_ = 0, height_ = 0;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapchain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depth_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> dsv_;
};

} // namespace XWe::DX::DX11
#endif
