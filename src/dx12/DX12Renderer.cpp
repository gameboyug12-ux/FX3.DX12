#ifdef _WIN32
#include "XWe/DX/DX12/DX12Renderer.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <d3dcompiler.h>
#include <cmath>

namespace XWe::DX::DX12 {
namespace {
D3D12_HEAP_PROPERTIES Heap(D3D12_HEAP_TYPE type) noexcept {
    D3D12_HEAP_PROPERTIES p{};p.Type=type;p.CreationNodeMask=1;p.VisibleNodeMask=1;return p;
}
D3D12_RESOURCE_DESC BufferDesc(UINT64 bytes) noexcept {
    D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;
    d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;
    d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;
}
}
HRESULT DX12Mesh::UploadBuffer(ID3D12Device* device,ID3D12GraphicsCommandList* list,
    const void* data,UINT64 bytes,Microsoft::WRL::ComPtr<ID3D12Resource>& output,
    D3D12_RESOURCE_STATES final_state) noexcept {
    if(!device||!list||!data||!bytes)return E_INVALIDARG;
    auto desc=BufferDesc(bytes);auto default_heap=Heap(D3D12_HEAP_TYPE_DEFAULT);
    HRESULT hr=device->CreateCommittedResource(&default_heap,D3D12_HEAP_FLAG_NONE,&desc,
        D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&output));if(FAILED(hr))return hr;
    auto upload_heap=Heap(D3D12_HEAP_TYPE_UPLOAD);
    Microsoft::WRL::ComPtr<ID3D12Resource> upload;
    hr=device->CreateCommittedResource(&upload_heap,D3D12_HEAP_FLAG_NONE,&desc,
        D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&upload));if(FAILED(hr))return hr;
    void* mapped=nullptr;D3D12_RANGE read{0,0};
    hr=upload->Map(0,&read,&mapped);if(FAILED(hr))return hr;
    std::memcpy(mapped,data,static_cast<std::size_t>(bytes));upload->Unmap(0,nullptr);
    // Caller must keep this upload allocation alive until the submission fence completes.
    // Retain it on the mesh; this is safer than a temporary local upload resource.
    upload_resources_.push_back(upload);
    list->CopyBufferRegion(output.Get(),0,upload.Get(),0,bytes);
    D3D12_RESOURCE_BARRIER barrier{};barrier.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource=output.Get();barrier.Transition.StateBefore=D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter=final_state;barrier.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    list->ResourceBarrier(1,&barrier);
    // Upload lifetime must extend until the command list's fence completes. Keep it attached
    // to the output resource through the renderer's deferred-retirement queue in production.
    return S_OK;
}
HRESULT DX12Mesh::Create(ID3D12Device* device,ID3D12GraphicsCommandList* list,
    const Mesh::MeshData& data) noexcept {
    if(!data.Validate()||data.vertices.size()>UINT_MAX||data.indices.size()>UINT_MAX)return E_INVALIDARG;
    Reset();
    if(data.vertices.empty()||data.indices.empty()||data.vertices.size()>UINT64_MAX/sizeof(Mesh::Vertex)||data.indices.size()>UINT64_MAX/sizeof(std::uint32_t))return E_INVALIDARG;
    const UINT64 vb=static_cast<UINT64>(data.vertices.size())*sizeof(Mesh::Vertex);
    const UINT64 ib=static_cast<UINT64>(data.indices.size())*sizeof(std::uint32_t);
    HRESULT hr=UploadBuffer(device,list,data.vertices.data(),vb,vertex_buffer_,D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    if(FAILED(hr))return hr;
    hr=UploadBuffer(device,list,data.indices.data(),ib,index_buffer_,D3D12_RESOURCE_STATE_INDEX_BUFFER);
    if(FAILED(hr)){Reset();return hr;}
    vertex_view_={vertex_buffer_->GetGPUVirtualAddress(),static_cast<UINT>(vb),sizeof(Mesh::Vertex)};
    index_view_={index_buffer_->GetGPUVirtualAddress(),static_cast<UINT>(ib),DXGI_FORMAT_R32_UINT};
    index_count_=static_cast<UINT>(data.indices.size());return S_OK;
}

HRESULT DX12Renderer::CreatePipeline() noexcept {
    static const char* shader = R"(
cbuffer DrawConstants : register(b0) { float4 DrawColor; };
struct VSIn { float3 position : POSITION; };
struct VSOut { float4 position : SV_POSITION; };
VSOut VSMain(VSIn input) { VSOut o; o.position=float4(input.position,1.0); return o; }
float4 PSMain(VSOut input) : SV_TARGET { return DrawColor; }
)";
    Microsoft::WRL::ComPtr<ID3DBlob> vs,ps,errors;
    HRESULT hr=D3DCompile(shader,std::strlen(shader),nullptr,nullptr,nullptr,"VSMain","vs_5_0",D3DCOMPILE_ENABLE_STRICTNESS,0,&vs,&errors);
    if(FAILED(hr))return hr;
    errors.Reset();
    hr=D3DCompile(shader,std::strlen(shader),nullptr,nullptr,nullptr,"PSMain","ps_5_0",D3DCOMPILE_ENABLE_STRICTNESS,0,&ps,&errors);
    if(FAILED(hr))return hr;
    D3D12_ROOT_PARAMETER parameter{};parameter.ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameter.Constants.ShaderRegister=0;parameter.Constants.RegisterSpace=0;parameter.Constants.Num32BitValues=4;
    parameter.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=1;rs.pParameters=&parameter;
    rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    Microsoft::WRL::ComPtr<ID3DBlob> serialized;
    hr=D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&serialized,&errors);if(FAILED(hr))return hr;
    hr=device_->CreateRootSignature(0,serialized->GetBufferPointer(),serialized->GetBufferSize(),IID_PPV_ARGS(&root_signature_));if(FAILED(hr))return hr;
    D3D12_INPUT_ELEMENT_DESC input{};input.SemanticName="POSITION";input.Format=DXGI_FORMAT_R32G32B32_FLOAT;input.InputSlot=0;input.AlignedByteOffset=0;input.InputSlotClass=D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};p.pRootSignature=root_signature_.Get();
    p.VS={vs->GetBufferPointer(),vs->GetBufferSize()};p.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
    p.BlendState.AlphaToCoverageEnable=FALSE;p.BlendState.IndependentBlendEnable=FALSE;
    auto& blend=p.BlendState.RenderTarget[0];blend.BlendEnable=FALSE;blend.LogicOpEnable=FALSE;
    blend.SrcBlend=D3D12_BLEND_ONE;blend.DestBlend=D3D12_BLEND_ZERO;blend.BlendOp=D3D12_BLEND_OP_ADD;
    blend.SrcBlendAlpha=D3D12_BLEND_ONE;blend.DestBlendAlpha=D3D12_BLEND_ZERO;blend.BlendOpAlpha=D3D12_BLEND_OP_ADD;
    blend.LogicOp=D3D12_LOGIC_OP_NOOP;blend.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
    p.SampleMask=UINT_MAX;p.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;p.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;
    p.RasterizerState.FrontCounterClockwise=FALSE;p.RasterizerState.DepthBias=D3D12_DEFAULT_DEPTH_BIAS;
    p.RasterizerState.DepthBiasClamp=D3D12_DEFAULT_DEPTH_BIAS_CLAMP;p.RasterizerState.SlopeScaledDepthBias=D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    p.RasterizerState.DepthClipEnable=TRUE;p.RasterizerState.MultisampleEnable=FALSE;p.RasterizerState.AntialiasedLineEnable=FALSE;
    p.RasterizerState.ForcedSampleCount=0;p.RasterizerState.ConservativeRaster=D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
    p.DepthStencilState.DepthEnable=TRUE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;p.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;p.DepthStencilState.StencilEnable=FALSE;
    p.InputLayout={&input,1};p.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    p.NumRenderTargets=1;p.RTVFormats[0]=color_format_;p.DSVFormat=DXGI_FORMAT_D32_FLOAT;p.SampleDesc.Count=1;
    return device_->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&pipeline_state_));
}
void DX12Renderer::SetDrawColor(float r,float g,float b,float a) noexcept {
    const float values[4]{r,g,b,a};
    for(int i=0;i<4;++i)draw_color_[i]=std::isfinite(values[i])?std::clamp(values[i],0.0f,1.0f):1.0f;
}

HRESULT DX12Renderer::Initialize(HWND window,UINT width,UINT height,DXGI_FORMAT format,bool debug) noexcept {
    if(!window||!width||!height)return E_INVALIDARG;
    Shutdown();window_=window;width_=width;height_=height;color_format_=format;
#if defined(_DEBUG)
    if(debug){Microsoft::WRL::ComPtr<ID3D12Debug> layer;if(SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&layer))))layer->EnableDebugLayer();}
#else
    (void)debug;
#endif
    UINT flags=0;
#if defined(_DEBUG)
    if(debug)flags|=DXGI_CREATE_FACTORY_DEBUG;
#endif
    HRESULT hr=CreateDXGIFactory2(flags,IID_PPV_ARGS(&factory_));if(FAILED(hr))return hr;
    for(UINT i=0;;++i){
        Microsoft::WRL::ComPtr<IDXGIAdapter1> candidate;
        hr=factory_->EnumAdapterByGpuPreference(i,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&candidate));
        if(hr==DXGI_ERROR_NOT_FOUND)break;if(FAILED(hr))return hr;
        DXGI_ADAPTER_DESC1 d{};candidate->GetDesc1(&d);if(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
        if(SUCCEEDED(D3D12CreateDevice(candidate.Get(),D3D_FEATURE_LEVEL_11_0,__uuidof(ID3D12Device),nullptr))){adapter_=candidate;break;}
    }
    if(!adapter_){hr=factory_->EnumWarpAdapter(IID_PPV_ARGS(&adapter_));if(FAILED(hr))return hr;}
    if(FAILED(D3D12CreateDevice(adapter_.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device_))))return DXGI_ERROR_UNSUPPORTED;
    D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr=device_->CreateCommandQueue(&q,IID_PPV_ARGS(&queue_));if(FAILED(hr))return hr;
    DXGI_SWAP_CHAIN_DESC1 sd{};sd.Width=width;sd.Height=height;sd.Format=format;sd.SampleDesc.Count=1;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=BufferCount;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> sc;
    hr=factory_->CreateSwapChainForHwnd(queue_.Get(),window_,&sd,nullptr,nullptr,&sc);if(FAILED(hr))return hr;
    hr=factory_->MakeWindowAssociation(window_,DXGI_MWA_NO_ALT_ENTER);if(FAILED(hr))return hr;
    hr=sc.As(&swapchain_);if(FAILED(hr))return hr;frame_index_=swapchain_->GetCurrentBackBufferIndex();
    D3D12_DESCRIPTOR_HEAP_DESC rh{};rh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;rh.NumDescriptors=BufferCount;
    hr=device_->CreateDescriptorHeap(&rh,IID_PPV_ARGS(&rtv_heap_));if(FAILED(hr))return hr;
    rtv_increment_=device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_DESCRIPTOR_HEAP_DESC dh{};dh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_DSV;dh.NumDescriptors=1;
    hr=device_->CreateDescriptorHeap(&dh,IID_PPV_ARGS(&dsv_heap_));if(FAILED(hr))return hr;
    for(UINT i=0;i<BufferCount;++i){hr=device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocators_[i]));if(FAILED(hr))return hr;}
    hr=device_->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocators_[frame_index_].Get(),nullptr,IID_PPV_ARGS(&command_list_));if(FAILED(hr))return hr;
    hr=command_list_->Close();if(FAILED(hr))return hr;
    hr=device_->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence_));if(FAILED(hr))return hr;
    fence_event_=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!fence_event_)return HRESULT_FROM_WIN32(GetLastError());
    return CreateSizeResources(width,height);
}
HRESULT DX12Renderer::CreateSizeResources(UINT width,UINT height) noexcept {
    if(!device_||!swapchain_||!rtv_heap_||!dsv_heap_)return E_UNEXPECTED;
    for(UINT i=0;i<BufferCount;++i)backbuffers_[i].Reset();depth_.Reset();
    D3D12_CPU_DESCRIPTOR_HANDLE h=rtv_heap_->GetCPUDescriptorHandleForHeapStart();
    for(UINT i=0;i<BufferCount;++i){HRESULT hr=swapchain_->GetBuffer(i,IID_PPV_ARGS(&backbuffers_[i]));if(FAILED(hr))return hr;
        device_->CreateRenderTargetView(backbuffers_[i].Get(),nullptr,h);h.ptr+=rtv_increment_;}
    D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=width;d.Height=height;
    d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_D32_FLOAT;d.SampleDesc.Count=1;
    d.Flags=D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    D3D12_CLEAR_VALUE cv{};cv.Format=DXGI_FORMAT_D32_FLOAT;cv.DepthStencil.Depth=1.0f;
    auto hp=Heap(D3D12_HEAP_TYPE_DEFAULT);
    HRESULT hr=device_->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,
        D3D12_RESOURCE_STATE_DEPTH_WRITE,&cv,IID_PPV_ARGS(&depth_));if(FAILED(hr))return hr;
    device_->CreateDepthStencilView(depth_.Get(),nullptr,dsv_heap_->GetCPUDescriptorHandleForHeapStart());
    width_=width;height_=height;return S_OK;
}
HRESULT DX12Renderer::WaitForGpu() noexcept {
    if(!queue_||!fence_||!fence_event_)return E_UNEXPECTED;
    UINT64 v=0;for(auto&x:fence_values_)v=(std::max)(v,x);++v;
    HRESULT hr=queue_->Signal(fence_.Get(),v);if(FAILED(hr))return hr;
    if(fence_->GetCompletedValue()<v){hr=fence_->SetEventOnCompletion(v,fence_event_);if(FAILED(hr))return hr;
        if(WaitForSingleObject(fence_event_,INFINITE)!=WAIT_OBJECT_0)return E_FAIL;}
    for(auto&x:fence_values_)x=v;return S_OK;
}
HRESULT DX12Renderer::Resize(UINT width,UINT height) noexcept {
    if(!swapchain_||!width||!height)return E_INVALIDARG;
    HRESULT hr=WaitForGpu();if(FAILED(hr))return hr;
    for(auto&b:backbuffers_)b.Reset();depth_.Reset();
    hr=swapchain_->ResizeBuffers(BufferCount,width,height,color_format_,0);if(FAILED(hr))return hr;
    frame_index_=swapchain_->GetCurrentBackBufferIndex();return CreateSizeResources(width,height);
}
HRESULT DX12Renderer::BeginFrame(const float clear[4]) noexcept {
    if(!IsInitialized()||!clear)return E_INVALIDARG;
    HRESULT hr=allocators_[frame_index_]->Reset();if(FAILED(hr))return hr;
    hr=command_list_->Reset(allocators_[frame_index_].Get(),nullptr);if(FAILED(hr))return hr;
    D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource=backbuffers_[frame_index_].Get();b.Transition.StateBefore=D3D12_RESOURCE_STATE_PRESENT;
    b.Transition.StateAfter=D3D12_RESOURCE_STATE_RENDER_TARGET;b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    command_list_->ResourceBarrier(1,&b);
    auto r=rtv_heap_->GetCPUDescriptorHandleForHeapStart();r.ptr+=static_cast<SIZE_T>(frame_index_)*rtv_increment_;
    auto d=dsv_heap_->GetCPUDescriptorHandleForHeapStart();command_list_->OMSetRenderTargets(1,&r,FALSE,&d);
    command_list_->ClearRenderTargetView(r,clear,0,nullptr);
    command_list_->ClearDepthStencilView(d,D3D12_CLEAR_FLAG_DEPTH,1.0f,0,0,nullptr);
    D3D12_VIEWPORT vp{0,0,static_cast<float>(width_),static_cast<float>(height_),0,1};
    D3D12_RECT sr{0,0,static_cast<LONG>(width_),static_cast<LONG>(height_)};
    command_list_->RSSetViewports(1,&vp);command_list_->RSSetScissorRects(1,&sr);return S_OK;
}
HRESULT DX12Renderer::Draw(const DX12Mesh& mesh) noexcept {
    if(!command_list_||!mesh.IsReady())return E_INVALIDARG;
    auto vb=mesh.VertexView();auto ib=mesh.IndexView();
    command_list_->SetGraphicsRootSignature(root_signature_.Get());command_list_->SetPipelineState(pipeline_state_.Get());
    command_list_->SetGraphicsRoot32BitConstants(0,4,draw_color_,0);
    command_list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    command_list_->IASetVertexBuffers(0,1,&vb);command_list_->IASetIndexBuffer(&ib);
    command_list_->DrawIndexedInstanced(mesh.IndexCount(),1,0,0,0);return S_OK;
}
HRESULT DX12Renderer::EndFrame(bool vsync) noexcept {
    if(!command_list_||!queue_||!swapchain_)return E_UNEXPECTED;
    D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource=backbuffers_[frame_index_].Get();b.Transition.StateBefore=D3D12_RESOURCE_STATE_RENDER_TARGET;
    b.Transition.StateAfter=D3D12_RESOURCE_STATE_PRESENT;b.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    command_list_->ResourceBarrier(1,&b);HRESULT hr=command_list_->Close();if(FAILED(hr))return hr;
    ID3D12CommandList* lists[]={command_list_.Get()};queue_->ExecuteCommandLists(1,lists);
    const UINT submitted=frame_index_;
    const UINT64 v=fence_values_[submitted]+1;hr=queue_->Signal(fence_.Get(),v);if(FAILED(hr))return hr;
    fence_values_[submitted]=v;
    hr=swapchain_->Present(vsync?1:0,0);if(FAILED(hr))return hr;
    frame_index_=swapchain_->GetCurrentBackBufferIndex();
    if(fence_->GetCompletedValue()<fence_values_[frame_index_]){
        hr=fence_->SetEventOnCompletion(fence_values_[frame_index_],fence_event_);if(FAILED(hr))return hr;
        if(WaitForSingleObject(fence_event_,INFINITE)!=WAIT_OBJECT_0)return E_FAIL;
    }
    return S_OK;
}
void DX12Renderer::Shutdown() noexcept {
    if(queue_&&fence_&&fence_event_)WaitForGpu();
    command_list_.Reset();pipeline_state_.Reset();root_signature_.Reset();for(auto&a:allocators_)a.Reset();
    for(auto&b:backbuffers_)b.Reset();depth_.Reset();rtv_heap_.Reset();dsv_heap_.Reset();
    swapchain_.Reset();queue_.Reset();device_.Reset();adapter_.Reset();factory_.Reset();fence_.Reset();
    if(fence_event_){CloseHandle(fence_event_);fence_event_=nullptr;}
    window_=nullptr;width_=height_=frame_index_=rtv_increment_=0;fence_values_[0]=fence_values_[1]=0;
}
}
#endif
