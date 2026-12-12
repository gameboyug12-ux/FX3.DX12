#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "XWe/DX/DX12/DX12Renderer.hpp"

namespace {
LRESULT CALLBACK GameWndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    const wchar_t* className=L"XWeDeferredGameWindow";
    WNDCLASSEXW wc{sizeof(wc)}; wc.hInstance=instance; wc.lpfnWndProc=GameWndProc;
    wc.lpszClassName=className; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.hbrBackground=nullptr;
    if(!RegisterClassExW(&wc)) return 1;
    HWND hwnd=CreateWindowExW(0,className,L"XWe Deferred Game - starter",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,
        nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 2;
    XWe::DX::DX12::DX12Renderer renderer;
    HRESULT hr=renderer.Initialize(hwnd,1280,720,DXGI_FORMAT_R8G8B8A8_UNORM,
#ifdef _DEBUG
        true
#else
        false
#endif
    );
    if(FAILED(hr)){MessageBoxW(hwnd,L"DX12 renderer initialization failed.",L"XWe",MB_ICONERROR);return 3;}
    ShowWindow(hwnd,show);
    const float clear[4]={0.025f,0.035f,0.055f,1.0f};
    MSG msg{};
    bool running=true;
    while(running) {
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT){running=false;break;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(!running) break;
        hr=renderer.BeginFrame(clear);
        if(SUCCEEDED(hr)) hr=renderer.EndFrame(true);
        if(FAILED(hr)){running=false;MessageBoxW(hwnd,L"Frame submission failed.",L"XWe",MB_ICONERROR);}
    }
    renderer.Shutdown();
    return static_cast<int>(msg.wParam);
}
