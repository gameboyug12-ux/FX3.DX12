#pragma once
#ifdef _WIN32
#include <Windows.h>
#include "XWe/Camera/Camera.hpp"
namespace XWe::Camera {
class Win32RawInput final {
public:
 bool Register(HWND hwnd)noexcept{RAWINPUTDEVICE d{0x01,0x02,RIDEV_INPUTSINK,hwnd};return RegisterRawInputDevices(&d,1,sizeof(d))!=FALSE;}
 void Handle(HWND hwnd,UINT msg,WPARAM,LPARAM lp,Camera& c)noexcept{
  if(msg==WM_SIZE)c.settings.Resize(LOWORD(lp),HIWORD(lp));
  if(msg==WM_INPUT){UINT n=0;GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,nullptr,&n,sizeof(RAWINPUTHEADER));
   if(!n||n>4096)return;alignas(RAWINPUT) BYTE b[4096];if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,b,&n,sizeof(RAWINPUTHEADER))!=n)return;
   auto*r=reinterpret_cast<RAWINPUT*>(b);if(r->header.dwType==RIM_TYPEMOUSE&&GetForegroundWindow()==hwnd)c.LookDelta(float(r->data.mouse.lLastX),float(r->data.mouse.lLastY));}
 }
};
}
#endif