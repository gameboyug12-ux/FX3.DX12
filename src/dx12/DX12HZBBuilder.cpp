#include "XWe/DX/DX12/DX12HZBBuilder.hpp"
#include <d3d12.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <vector>

namespace XWe::DX::DX12 {
HRESULT DX12HZBBuilder::Initialize(ID3D12Device* device,UINT width,UINT height,
                                    const void* dxil,SIZE_T bytes) noexcept {
    if(!device||!width||!height||!dxil||!bytes) return E_INVALIDARG;
    Shutdown(); device_=device; width_=std::max(1U,(width+1U)/2U); height_=std::max(1U,(height+1U)/2U);
    UINT w=width_,h=height_; mip_count_=1;
    while(w>1||h>1){w=std::max(1U,w/2U);h=std::max(1U,h/2U);++mip_count_;}
    D3D12_DESCRIPTOR_HEAP_DESC heap{}; heap.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heap.NumDescriptors=mip_count_*2; heap.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    HRESULT hr=device_->CreateDescriptorHeap(&heap,IID_PPV_ARGS(&descriptors_)); if(FAILED(hr)) return hr;
    descriptor_increment_=device_->GetDescriptorHandleIncrementSize(heap.Type);
    D3D12_RESOURCE_DESC rd{}; rd.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    rd.Width=width_;rd.Height=height_;rd.DepthOrArraySize=1;rd.MipLevels=static_cast<UINT16>(mip_count_);
    rd.Format=DXGI_FORMAT_R32_FLOAT;rd.SampleDesc.Count=1;rd.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;
    rd.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;
    hr=device_->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&rd,D3D12_RESOURCE_STATE_COMMON,
        nullptr,IID_PPV_ARGS(&pyramid_));if(FAILED(hr)) return hr;

    D3D12_DESCRIPTOR_RANGE ranges[2]{};
    ranges[0]={D3D12_DESCRIPTOR_RANGE_TYPE_SRV,1,0,0,0};
    ranges[1]={D3D12_DESCRIPTOR_RANGE_TYPE_UAV,1,0,0,0};
    D3D12_ROOT_PARAMETER params[3]{};
    for(UINT i=0;i<2;++i){params[i].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[i].DescriptorTable.NumDescriptorRanges=1;params[i].DescriptorTable.pDescriptorRanges=&ranges[i];
        params[i].ShaderVisibility=D3D12_SHADER_VISIBILITY_ALL;}
    params[2].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[2].Constants={0,0,4};params[2].ShaderVisibility=D3D12_SHADER_VISIBILITY_ALL;
    D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=3;rs.pParameters=params;
    rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_NONE;
    Microsoft::WRL::ComPtr<ID3DBlob> blob,err;
    hr=D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&blob,&err);if(FAILED(hr))return hr;
    hr=device_->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&root_signature_));
    if(FAILED(hr))return hr;
    D3D12_COMPUTE_PIPELINE_STATE_DESC pd{};pd.pRootSignature=root_signature_.Get();
    pd.CS={dxil,bytes};hr=device_->CreateComputePipelineState(&pd,IID_PPV_ARGS(&pipeline_));if(FAILED(hr))return hr;

    // UAV descriptors for each mip. SRVs are populated per Build because source depth varies.
    for(UINT mip=0;mip<mip_count_;++mip){
        D3D12_UNORDERED_ACCESS_VIEW_DESC u{};u.Format=DXGI_FORMAT_R32_FLOAT;
        u.ViewDimension=D3D12_UAV_DIMENSION_TEXTURE2D;u.Texture2D.MipSlice=mip;
        auto handle=descriptors_->GetCPUDescriptorHandleForHeapStart();
        handle.ptr += static_cast<SIZE_T>(2*mip+1)*descriptor_increment_;
        device_->CreateUnorderedAccessView(pyramid_.Get(),nullptr,&u,handle);
    }
    return S_OK;
}
HRESULT DX12HZBBuilder::Build(ID3D12GraphicsCommandList* cl,ID3D12Resource* depth,
                              D3D12_CPU_DESCRIPTOR_HANDLE depthSrv,bool reverseZ) noexcept {
    if(!cl||!depth||!pyramid_||!descriptors_||!pipeline_)return E_UNEXPECTED;
    // Copy the caller's depth SRV into this shader-visible heap's first slot.
    auto cpu=descriptors_->GetCPUDescriptorHandleForHeapStart();
    device_->CopyDescriptorsSimple(1,cpu,depthSrv,D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    UINT srcW=static_cast<UINT>(depth->GetDesc().Width),srcH=depth->GetDesc().Height;
    auto gpu=descriptors_->GetGPUDescriptorHandleForHeapStart();
    cl->SetDescriptorHeaps(1,descriptors_.GetAddressOf());
    cl->SetComputeRootSignature(root_signature_.Get());cl->SetPipelineState(pipeline_.Get());
    for(UINT mip=0;mip<mip_count_;++mip){
        auto srcCpu=cpu;srcCpu.ptr+=static_cast<SIZE_T>(2*mip)*descriptor_increment_;
        auto dstCpu=cpu;dstCpu.ptr+=static_cast<SIZE_T>(2*mip+1)*descriptor_increment_;
        if(mip>0){
            D3D12_SHADER_RESOURCE_VIEW_DESC s{};s.Format=DXGI_FORMAT_R32_FLOAT;
            s.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;s.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            s.Texture2D.MostDetailedMip=mip-1;s.Texture2D.MipLevels=1;
            device_->CreateShaderResourceView(pyramid_.Get(),&s,srcCpu);
        }
        UINT dw=std::max(1U,(srcW+1U)/2U),dh=std::max(1U,(srcH+1U)/2U);
        if(mip==0){dw=width_;dh=height_;}
        D3D12_RESOURCE_BARRIER toUav{};toUav.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        toUav.Transition.pResource=pyramid_.Get();toUav.Transition.Subresource=mip;
        toUav.Transition.StateBefore=D3D12_RESOURCE_STATE_COMMON;
        toUav.Transition.StateAfter=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        cl->ResourceBarrier(1,&toUav);
        auto srcGpu=gpu;srcGpu.ptr+=static_cast<UINT64>(2*mip)*descriptor_increment_;
        auto dstGpu=gpu;dstGpu.ptr+=static_cast<UINT64>(2*mip+1)*descriptor_increment_;
        cl->SetComputeRootDescriptorTable(0,srcGpu);cl->SetComputeRootDescriptorTable(1,dstGpu);
        UINT constants[4]={dw,dh,0U,reverseZ?1U:0U};cl->SetComputeRoot32BitConstants(2,4,constants,0);
        cl->Dispatch((dw+7U)/8U,(dh+7U)/8U,1);
        D3D12_RESOURCE_BARRIER barriers[2]{};
        barriers[0].Type=D3D12_RESOURCE_BARRIER_TYPE_UAV;barriers[0].UAV.pResource=pyramid_.Get();
        barriers[1].Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barriers[1].Transition.pResource=pyramid_.Get();barriers[1].Transition.Subresource=mip;
        barriers[1].Transition.StateBefore=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        barriers[1].Transition.StateAfter=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        cl->ResourceBarrier(2,barriers);
        srcW=dw;srcH=dh;
    }
    return S_OK;
}
void DX12HZBBuilder::Shutdown() noexcept {
    pipeline_.Reset();root_signature_.Reset();pyramid_.Reset();descriptors_.Reset();device_.Reset();
    width_=height_=mip_count_=descriptor_increment_=0;
}
}
