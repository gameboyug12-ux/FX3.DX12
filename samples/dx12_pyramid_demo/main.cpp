#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wrl.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <stdexcept>
#include <cstdint>
#include <cstdio>
#include <cstring>
using namespace Microsoft::WRL;
using namespace DirectX;
constexpr UINT FrameCount=2;
struct Vertex { XMFLOAT3 pos; XMFLOAT4 color; };
struct Constants { XMFLOAT4X4 mvp; };
HWND wnd{}; UINT frameIndex=0,rtvStep=0,cbvStep=0; UINT64 fenceVal=0; HANDLE fenceEvent{};
ComPtr<ID3D12Device> device; ComPtr<ID3D12CommandQueue> queue; ComPtr<IDXGISwapChain3> swapchain;
ComPtr<ID3D12DescriptorHeap> rtvHeap,cbvHeap; ComPtr<ID3D12Resource> targets[FrameCount],depth;
ComPtr<ID3D12CommandAllocator> allocs[FrameCount]; ComPtr<ID3D12GraphicsCommandList> cmd;
ComPtr<ID3D12Fence> fence; ComPtr<ID3D12RootSignature> root; ComPtr<ID3D12PipelineState> pso;
ComPtr<ID3D12Resource> vb,ib,cb; D3D12_VERTEX_BUFFER_VIEW vbv{}; D3D12_INDEX_BUFFER_VIEW ibv{};
UINT8* cbMapped{}; UINT indexCount=0; UINT width=1280,height=720;
void ck(HRESULT h){if(FAILED(h)){char msg[128]{};std::snprintf(msg,sizeof(msg),"HRESULT 0x%08X",static_cast<unsigned>(h));throw std::runtime_error(msg);}}
D3D12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE t){D3D12_HEAP_PROPERTIES p{};p.Type=t;p.CreationNodeMask=1;p.VisibleNodeMask=1;return p;}
D3D12_RESOURCE_DESC bufferDesc(UINT64 n){D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=n;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;}
void waitGPU(){UINT64 v=++fenceVal;ck(queue->Signal(fence.Get(),v));if(fence->GetCompletedValue()<v){ck(fence->SetEventOnCompletion(v,fenceEvent));WaitForSingleObject(fenceEvent,INFINITE);}}
ComPtr<ID3DBlob> compile(const char* src,const char* target){ComPtr<ID3DBlob>b,e;UINT flags=D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
flags|=D3DCOMPILE_DEBUG|D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
HRESULT h=D3DCompile(src,strlen(src),nullptr,nullptr,nullptr,target,"main",flags,0,&b,&e);if(FAILED(h))throw std::runtime_error(e?(const char*)e->GetBufferPointer():"Shader compile failed");return b;}
void createGeometry(){
 Vertex v[]={
 // pyramid apex and square base
 {{0,1.65f,0},{1,.28f,.18f,1}},{{-1,-.0f,-1},{.95f,.35f,.15f,1}},{{1,0,-1},{.9f,.18f,.12f,1}},{{1,0,1},{.75f,.12f,.1f,1}},{{-1,0,1},{.85f,.22f,.12f,1}},
 // ground quad vertices
 {{-12,-.04f,-12},{.20f,.38f,.22f,1}},{{-12,-.04f,12},{.20f,.38f,.22f,1}},{{12,-.04f,12},{.20f,.38f,.22f,1}},{{12,-.04f,-12},{.20f,.38f,.22f,1}}};
 uint16_t ix[]={0,1,2,0,2,3,0,3,4,0,4,1, 5,6,7,5,7,8};
 indexCount=sizeof(ix)/sizeof(ix[0]);UINT vbSize=sizeof(v),ibSize=sizeof(ix);
 auto up=heapProps(D3D12_HEAP_TYPE_UPLOAD);auto bd=bufferDesc(vbSize);
 ck(device->CreateCommittedResource(&up,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&vb)));
 void*p;ck(vb->Map(0,nullptr,&p));memcpy(p,v,sizeof(v));vb->Unmap(0,nullptr);
 bd=bufferDesc(ibSize);ck(device->CreateCommittedResource(&up,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&ib)));
 ck(ib->Map(0,nullptr,&p));memcpy(p,ix,sizeof(ix));ib->Unmap(0,nullptr);
 vbv={vb->GetGPUVirtualAddress(),vbSize,sizeof(Vertex)};ibv={ib->GetGPUVirtualAddress(),ibSize,DXGI_FORMAT_R16_UINT};
}
void initD3D(){
 ComPtr<IDXGIFactory6> f;ck(CreateDXGIFactory2(0,IID_PPV_ARGS(&f)));
 HRESULT deviceHr=D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device));
 if(FAILED(deviceHr)){
   ComPtr<IDXGIAdapter> warp;
   HRESULT warpHr=f->EnumWarpAdapter(IID_PPV_ARGS(&warp));
   if(SUCCEEDED(warpHr)) deviceHr=D3D12CreateDevice(warp.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device));
   if(FAILED(deviceHr)) throw std::runtime_error("D3D12 hardware and WARP device creation failed");
 }
 D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;ck(device->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)));
 DXGI_SWAP_CHAIN_DESC1 sd{};sd.Width=width;sd.Height=height;sd.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=FrameCount;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
 ComPtr<IDXGISwapChain1>s;ck(f->CreateSwapChainForHwnd(queue.Get(),wnd,&sd,nullptr,nullptr,&s));ck(s.As(&swapchain));ck(f->MakeWindowAssociation(wnd,DXGI_MWA_NO_ALT_ENTER));frameIndex=swapchain->GetCurrentBackBufferIndex();
 D3D12_DESCRIPTOR_HEAP_DESC rh{};rh.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;rh.NumDescriptors=FrameCount;ck(device->CreateDescriptorHeap(&rh,IID_PPV_ARGS(&rtvHeap)));rtvStep=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
 auto h=rtvHeap->GetCPUDescriptorHandleForHeapStart();for(UINT i=0;i<FrameCount;i++){ck(swapchain->GetBuffer(i,IID_PPV_ARGS(&targets[i])));device->CreateRenderTargetView(targets[i].Get(),nullptr,h);h.ptr+=rtvStep;ck(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocs[i])));}
 D3D12_DESCRIPTOR_HEAP_DESC ch{};ch.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;ch.NumDescriptors=1;ch.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;ck(device->CreateDescriptorHeap(&ch,IID_PPV_ARGS(&cbvHeap)));
 D3D12_ROOT_PARAMETER rp{};rp.ParameterType=D3D12_ROOT_PARAMETER_TYPE_CBV;rp.Descriptor.ShaderRegister=0;rp.ShaderVisibility=D3D12_SHADER_VISIBILITY_VERTEX;
 D3D12_ROOT_SIGNATURE_DESC rs{};rs.NumParameters=1;rs.pParameters=&rp;rs.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
 ComPtr<ID3DBlob> sig,err;ck(D3D12SerializeRootSignature(&rs,D3D_ROOT_SIGNATURE_VERSION_1,&sig,&err));ck(device->CreateRootSignature(0,sig->GetBufferPointer(),sig->GetBufferSize(),IID_PPV_ARGS(&root)));
 const char*vs="cbuffer C:register(b0){float4x4 mvp;}struct V{float3 p:POSITION;float4 c:COLOR;};struct O{float4 p:SV_POSITION;float4 c:COLOR;};O main(V i){O o;o.p=mul(float4(i.p,1),mvp);o.c=i.c;return o;}";
 const char*ps="struct I{float4 p:SV_POSITION;float4 c:COLOR;};float4 main(I i):SV_TARGET{return i.c;}";
 auto v=compile(vs,"vs_5_0"),b=compile(ps,"ps_5_0");D3D12_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
 D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};pd.pRootSignature=root.Get();pd.VS={v->GetBufferPointer(),v->GetBufferSize()};pd.PS={b->GetBufferPointer(),b->GetBufferSize()};pd.InputLayout={il,2};pd.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;pd.NumRenderTargets=1;pd.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;pd.SampleDesc.Count=1;pd.SampleMask=UINT_MAX;pd.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;pd.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;pd.RasterizerState.DepthClipEnable=TRUE;pd.BlendState.RenderTarget[0].RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
 pd.DepthStencilState.DepthEnable=FALSE;pd.DepthStencilState.StencilEnable=FALSE;ck(device->CreateGraphicsPipelineState(&pd,IID_PPV_ARGS(&pso)));
 auto up=heapProps(D3D12_HEAP_TYPE_UPLOAD);auto cbd=bufferDesc(256ull*FrameCount);ck(device->CreateCommittedResource(&up,D3D12_HEAP_FLAG_NONE,&cbd,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&cb)));ck(cb->Map(0,nullptr,(void**)&cbMapped));
 D3D12_CONSTANT_BUFFER_VIEW_DESC cv{};cv.BufferLocation=cb->GetGPUVirtualAddress();cv.SizeInBytes=256;device->CreateConstantBufferView(&cv,cbvHeap->GetCPUDescriptorHandleForHeapStart());cbvStep=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
 createGeometry();ck(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocs[0].Get(),pso.Get(),IID_PPV_ARGS(&cmd)));ck(cmd->Close());ck(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));fenceEvent=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!fenceEvent)throw std::runtime_error("Fence event failed");
}
void render(){
 ck(allocs[frameIndex]->Reset());ck(cmd->Reset(allocs[frameIndex].Get(),pso.Get()));
 float t=float(GetTickCount64())*.00045f;XMVECTOR eye=XMVectorSet(sinf(t)*5.4f,3.2f,cosf(t)*5.4f,1),at=XMVectorSet(0,.35f,0,1),up=XMVectorSet(0,1,0,0);
 XMMATRIX view=XMMatrixLookAtLH(eye,at,up),proj=XMMatrixPerspectiveFovLH(XM_PIDIV4,float(width)/height,.1f,100.f);
 auto mat=XMMatrixTranspose(XMMatrixIdentity()*view*proj);Constants c{};XMStoreFloat4x4(&c.mvp,mat);memcpy(cbMapped+frameIndex*256,&c,sizeof(c));
 D3D12_RESOURCE_BARRIER bar{};bar.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;bar.Transition.pResource=targets[frameIndex].Get();bar.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;bar.Transition.StateBefore=D3D12_RESOURCE_STATE_PRESENT;bar.Transition.StateAfter=D3D12_RESOURCE_STATE_RENDER_TARGET;cmd->ResourceBarrier(1,&bar);
 auto rh=rtvHeap->GetCPUDescriptorHandleForHeapStart();rh.ptr+=frameIndex*rtvStep;cmd->OMSetRenderTargets(1,&rh,FALSE,nullptr);float clear[]={.025f,.035f,.065f,1};cmd->ClearRenderTargetView(rh,clear,0,nullptr);D3D12_VIEWPORT vp{0,0,float(width),float(height),0,1};cmd->RSSetViewports(1,&vp);D3D12_RECT sc{0,0,(LONG)width,(LONG)height};cmd->RSSetScissorRects(1,&sc);
 cmd->SetGraphicsRootSignature(root.Get());cmd->SetPipelineState(pso.Get());cmd->SetGraphicsRootConstantBufferView(0,cb->GetGPUVirtualAddress()+frameIndex*256);cmd->IASetVertexBuffers(0,1,&vbv);cmd->IASetIndexBuffer(&ibv);cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cmd->DrawIndexedInstanced(indexCount,1,0,0,0);
 bar.Transition.StateBefore=D3D12_RESOURCE_STATE_RENDER_TARGET;bar.Transition.StateAfter=D3D12_RESOURCE_STATE_PRESENT;cmd->ResourceBarrier(1,&bar);ck(cmd->Close());ID3D12CommandList*ls[]={cmd.Get()};queue->ExecuteCommandLists(1,ls);ck(swapchain->Present(1,0));waitGPU();frameIndex=swapchain->GetCurrentBackBufferIndex();
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}if(m==WM_SIZE&&swapchain&&w!=SIZE_MINIMIZED){/* fixed-size sample */}return DefWindowProcW(h,m,w,l);}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,PWSTR,int show){try{WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=proc;wc.hInstance=hi;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"FX3PyramidDemo";RegisterClassExW(&wc);RECT r{0,0,(LONG)width,(LONG)height};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);wnd=CreateWindowW(wc.lpszClassName,L"FX3 DX12 — 3D Pyramid + Ground + Camera",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,hi,nullptr);if(!wnd)throw std::runtime_error("Window creation failed");initD3D();ShowWindow(wnd,show);MSG m{};while(m.message!=WM_QUIT){if(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}else render();}waitGPU();if(cbMapped)cb->Unmap(0,nullptr);if(fenceEvent)CloseHandle(fenceEvent);return(int)m.wParam;}catch(const std::exception& e){wchar_t msg[512]{};MultiByteToWideChar(CP_UTF8,0,e.what(),-1,msg,512);MessageBoxW(nullptr,msg,L"FX3 DX12 Pyramid — initialization/render error",MB_ICONERROR);if(fenceEvent)CloseHandle(fenceEvent);return 1;}catch(...){MessageBoxW(nullptr,L"Unknown initialization/render failure.",L"FX3 DX12",MB_ICONERROR);if(fenceEvent)CloseHandle(fenceEvent);return 1;}}
