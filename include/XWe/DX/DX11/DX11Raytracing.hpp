#pragma once
#if defined(_WIN32)
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
#include <vector>

namespace XWe::DX::DX11 {
/* Compute-based software ray tracing for D3D11 (SM5).
   This is not DXR/hardware RT; it provides a portable fallback on D3D11 GPUs. */
struct RTVertex { float x,y,z; };
struct RTTriangle { RTVertex a,b,c; };
struct RTRayCamera {
    float origin[3]{0.0f,0.0f,-3.0f};
    float forward[3]{0.0f,0.0f,1.0f};
    float right[3]{1.0f,0.0f,0.0f};
    float up[3]{0.0f,1.0f,0.0f};
    float vertical_fov_radians=1.0471975512f;
};
class DX11Raytracing final {
public:
    HRESULT Initialize(ID3D11Device* device) noexcept;
    HRESULT SetTriangles(const RTTriangle* triangles,uint32_t count) noexcept;
    HRESULT CreateOutput(uint32_t width,uint32_t height) noexcept;
    HRESULT Dispatch(ID3D11DeviceContext* context,const RTRayCamera& camera) noexcept;
    void Shutdown() noexcept;
    ID3D11Texture2D* OutputTexture() const noexcept { return output_.Get(); }
    ID3D11UnorderedAccessView* OutputUAV() const noexcept { return output_uav_.Get(); }
    ID3D11ShaderResourceView* OutputSRV() const noexcept { return output_srv_.Get(); }
    uint32_t Width() const noexcept { return width_; }
    uint32_t Height() const noexcept { return height_; }
private:
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> shader_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> triangle_buffer_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> triangle_srv_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> output_;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> output_uav_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> output_srv_;
    uint32_t triangle_count_=0,width_=0,height_=0;
};
}
#endif
