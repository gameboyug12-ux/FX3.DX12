#pragma once
#ifdef _WIN32
#include <Windows.h>
#include <string>
namespace XWe::Platform {
class Win32Window final {
public:
 Win32Window()=default; ~Win32Window(){Destroy();}
 Win32Window(const Win32Window&)=delete; Win32Window& operator=(const Win32Window&)=delete;
 bool Create(HINSTANCE instance,const wchar_t* title,int width,int height,
             DWORD style=WS_OVERLAPPEDWINDOW,DWORD exStyle=0) noexcept {
  Destroy(); instance_=instance;
  WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.hInstance=instance;
  wc.lpfnWndProc=&Win32Window::WndProc;wc.lpszClassName=L"XWeNativeWindow";
  wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=nullptr;
  if(!RegisterClassExW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
  hwnd_=CreateWindowExW(exStyle,wc.lpszClassName,title,style,CW_USEDEFAULT,CW_USEDEFAULT,
                        width,height,nullptr,nullptr,instance,this);
  return hwnd_!=nullptr;
 }
 void Show(int command=SW_SHOW) noexcept {if(hwnd_)ShowWindow(hwnd_,command);}
 void Destroy() noexcept {if(hwnd_&&IsWindow(hwnd_))DestroyWindow(hwnd_);hwnd_=nullptr;}
 HWND Get()const noexcept{return hwnd_;}
 bool Pump(bool& quit) noexcept {MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
  if(msg.message==WM_QUIT){quit=true;return false;}TranslateMessage(&msg);DispatchMessageW(&msg);}return true;}
 static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){
  auto* self=reinterpret_cast<Win32Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
  if(m==WM_NCCREATE){auto* cs=reinterpret_cast<CREATESTRUCTW*>(l);self=static_cast<Win32Window*>(cs->lpCreateParams);
   SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));if(self)self->hwnd_=h;}
  if(self&&self->callback_)return self->callback_(h,m,w,l);
  if(m==WM_CLOSE){DestroyWindow(h);return 0;}if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
  return DefWindowProcW(h,m,w,l);
 }
 using MessageCallback=LRESULT(CALLBACK*)(HWND,UINT,WPARAM,LPARAM);
 void SetMessageCallback(MessageCallback cb)noexcept{callback_=cb;}
private: HINSTANCE instance_=nullptr;HWND hwnd_=nullptr;MessageCallback callback_=nullptr;
};
}
#endif
