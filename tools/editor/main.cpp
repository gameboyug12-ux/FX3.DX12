#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include "XWe/DX/DX12/DX12RaytracingApi.hpp"

namespace {
constexpr COLORREF kBg = RGB(24, 25, 28), kPanel = RGB(31, 32, 36);
constexpr COLORREF kHeader = RGB(39, 40, 45), kAccent = RGB(58, 126, 205);
HWND gWindow{};
bool gPlaying = false;
int gSelected = 0;
std::wstring gStatus = L"Starting DXR diagnostics...";
std::wstring gDxrDiagnostic = L"DXR preview backend not yet dispatching rays";
Microsoft::WRL::ComPtr<ID3D12Device> gDxrDevice;
std::unique_ptr<XWe::DX::DX12::DX12RaytracingApi> gDxrApi;

void InitializeDxrDiagnostics() {
    HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0,
                                   IID_PPV_ARGS(&gDxrDevice));
    if (FAILED(hr)) {
        gDxrDiagnostic = L"D3D12 device creation failed (HRESULT " +
            std::to_wstring(static_cast<unsigned long>(hr)) + L")";
        gStatus = gDxrDiagnostic;
        return;
    }
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
    hr = gDxrDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5,
                                         &options, sizeof(options));
    if (FAILED(hr) || options.RaytracingTier == D3D12_RAYTRACING_TIER_NOT_SUPPORTED) {
        gDxrDiagnostic = L"GPU/driver reports DXR unsupported";
        gStatus = gDxrDiagnostic;
        return;
    }
    gDxrApi = std::make_unique<XWe::DX::DX12::DX12RaytracingApi>();
    hr = gDxrApi->Initialize(gDxrDevice.Get());
    if (FAILED(hr)) {
        gDxrDiagnostic = L"DXR device interface init failed (HRESULT " +
            std::to_wstring(static_cast<unsigned long>(hr)) + L")";
        gStatus = gDxrDiagnostic;
        return;
    }
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const auto library = std::filesystem::path(exe).parent_path() / L"shaders" / L"pathtrace.dxil";
    hr = gDxrApi->CreatePipeline(library.wstring(), 1);
    if (FAILED(hr)) {
        gDxrDiagnostic = L"DXR tier available; pipeline creation failed (HRESULT " +
            std::to_wstring(static_cast<unsigned long>(hr)) + L")";
        gStatus = gDxrDiagnostic;
        return;
    }
    gDxrDiagnostic = L"DXR 1.0 supported; state object created. Ray dispatch/output hookup pending.";
    gStatus = L"DXR supported | pipeline created | viewport dispatch pending";
}
const wchar_t* gObjects[] = { L"DirectionalLight", L"Camera", L"Floor", L"PhysicsSphere_01", L"PhysicsSphere_02", L"PhysicsSphere_03" };

void Fill(HDC dc, RECT r, COLORREF c) { HBRUSH b=CreateSolidBrush(c); FillRect(dc,&r,b); DeleteObject(b); }
void Text(HDC dc, int x, int y, const wchar_t* s, COLORREF c=RGB(220,221,224), int size=12, bool bold=false) {
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc,c);
    HFONT f=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    auto old=SelectObject(dc,f); TextOutW(dc,x,y,s,(int)wcslen(s)); SelectObject(dc,old); DeleteObject(f);
}
void Panel(HDC dc, RECT r, const wchar_t* title) {
    Fill(dc,r,kPanel); RECT h{r.left,r.top,r.right,r.top+27}; Fill(dc,h,kHeader);
    Text(dc,r.left+10,r.top+6,title,RGB(190,192,198),11,true);
    HPEN p=CreatePen(PS_SOLID,1,RGB(15,16,18)); auto old=SelectObject(dc,p);
    MoveToEx(dc,r.left,r.top,nullptr); LineTo(dc,r.right,r.top); LineTo(dc,r.right,r.bottom); LineTo(dc,r.left,r.bottom); LineTo(dc,r.left,r.top);
    SelectObject(dc,old); DeleteObject(p);
}
void LayoutPaint(HWND hwnd, HDC dc) {
    RECT c; GetClientRect(hwnd,&c); Fill(dc,c,kBg);
    const int w=c.right,h=c.bottom, top=72,bottom=24,left=238,right=292;
    RECT menu{0,0,w,28}; Fill(dc,menu,RGB(29,30,33));
    Text(dc,12,7,L"FX3",RGB(90,166,255),13,true); Text(dc,43,8,L"DX12  |  File   Edit   Assets   Actor   Window   Help",RGB(190,192,198),11);
    RECT toolbar{0,28,w,top}; Fill(dc,toolbar,RGB(34,35,39));
    Text(dc,14,44,L"+ New",RGB(230,230,232),12,true); Text(dc,83,44,L"Save",RGB(210,210,214),12);
    Text(dc,w/2-76,43,L"◀",RGB(180,184,190),14); Text(dc,w/2-48,44,gPlaying?L"Playing":L"Play",gPlaying?RGB(100,220,130):RGB(230,230,232),12,true);
    Text(dc,w/2+16,44,L"Pause",RGB(195,195,200),12); Text(dc,w/2+70,44,L"Stop",RGB(195,195,200),12);
    Text(dc,w-190,44,L"Perspective   Lit",RGB(185,188,194),11);
    RECT hierarchy{0,top,left,h-bottom}; Panel(dc,hierarchy,L"WORLD OUTLINER");
    Text(dc,12,top+36,L"Search actors...",RGB(112,114,120),11);
    for(int i=0;i<6;i++){ int y=top+62+i*24; if(i==gSelected){RECT sel{6,y-3,left-6,y+19};Fill(dc,sel,RGB(48,73,102));}
        Text(dc,16,y,gObjects[i],i==gSelected?RGB(255,255,255):RGB(200,201,205),11); }
    RECT content{left,top,w-right,h-bottom}; Panel(dc,content,L"VIEWPORT  |  PERSPECTIVE");
    // Perspective grid and axis guides (viewport scaffold; renderer hookup is a separate stage).
    int cx=(content.left+content.right)/2, cy=(content.top+content.bottom)/2+25;
    HPEN grid=CreatePen(PS_SOLID,1,RGB(49,51,56)); auto old=SelectObject(dc,grid);
    for(int i=-12;i<=12;i++){ MoveToEx(dc,cx+i*22,cy-110,nullptr);LineTo(dc,cx+i*44,content.bottom-16); }
    for(int i=0;i<13;i++){int yy=cy+i*i*2;MoveToEx(dc,content.left+12,yy,nullptr);LineTo(dc,content.right-12,yy);}
    SelectObject(dc,old);DeleteObject(grid);
    Text(dc,content.left+18,content.top+40,L"Scene viewport",RGB(120,124,132),12,true);
    Text(dc,content.left+18,content.top+60,gDxrDiagnostic.c_str(),RGB(100,150,190),10);
    Text(dc,cx-36,cy-10,L"XYZ",RGB(85,150,225),12,true);
    RECT inspector{w-right,top,w,h-bottom}; Panel(dc,inspector,L"DETAILS");
    Text(dc,w-right+12,top+38,gObjects[gSelected],RGB(230,231,234),12,true);
    Text(dc,w-right+12,top+68,L"Transform",RGB(150,185,225),11,true);
    Text(dc,w-right+18,top+94,L"Location",RGB(195,196,200),11);
    Text(dc,w-right+24,top+116,L"X       0.00",RGB(170,172,178),11);
    Text(dc,w-right+24,top+138,L"Y       0.00",RGB(170,172,178),11);
    Text(dc,w-right+24,top+160,L"Z       0.00",RGB(170,172,178),11);
    Text(dc,w-right+18,top+190,L"Rotation",RGB(195,196,200),11);
    Text(dc,w-right+18,top+216,L"Scale",RGB(195,196,200),11);
    Text(dc,w-right+12,top+252,L"Components",RGB(150,185,225),11,true);
    Text(dc,w-right+18,top+278,L"+ Add Component",RGB(95,165,245),11);
    RECT lower{left,h-bottom-124,w-right,h-bottom}; Panel(dc,lower,L"CONTENT BROWSER");
    Text(dc,left+14,h-bottom-87,L"Content",RGB(200,202,206),11); Text(dc,left+90,h-bottom-87,L"Materials",RGB(155,158,164),11);
    Text(dc,left+14,h-bottom-58,L"  Engine     Maps     Materials     Meshes     Textures",RGB(170,173,180),11);
    RECT status{0,h-bottom,w,h}; Fill(dc,status,RGB(27,28,31)); Text(dc,10,h-bottom+6,gStatus.c_str(),RGB(155,158,164),10);
}
LRESULT CALLBACK Proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);LayoutPaint(hwnd,dc);EndPaint(hwnd,&ps);return 0;}
    case WM_LBUTTONDOWN:{int x=LOWORD(lp),y=HIWORD(lp);RECT c;GetClientRect(hwnd,&c);int top=72;
        if(y>=top+59&&x<238){int idx=(y-(top+59))/24;if(idx>=0&&idx<6)gSelected=idx;}
        if(y>=28&&y<72){if(x>c.right/2-60&&x<c.right/2+15){gPlaying=!gPlaying;gStatus=gPlaying?L"Play mode started (preview shell)":L"Play mode stopped";}}
        InvalidateRect(hwnd,nullptr,FALSE);return 0;}
    case WM_SIZE:InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE, PWSTR,int show){
    WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=Proc;wc.lpszClassName=L"FX3Editor051";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    RegisterClassW(&wc);gWindow=CreateWindowW(wc.lpszClassName,L"FX3.DX12 Editor — 0.5.1",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,1440,900,nullptr,nullptr,inst,nullptr);
    if(!gWindow)return 1;
    InitializeDxrDiagnostics();
    ShowWindow(gWindow,show);UpdateWindow(gWindow);
    MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return (int)m.wParam;
}
