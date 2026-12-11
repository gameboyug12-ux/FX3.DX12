#pragma once

#include "XWe/Input/InputActions.hpp"
#include <array>
#include <cstdint>
#include <string_view>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace XWe::Input {

// Platform-neutral state tracker. Host events are fed through SetKey/SetMouseButton;
// Update() computes pressed/released edges and resets relative mouse movement.
class Input final {
public:
    static constexpr std::size_t KeyCount = 256;
    static constexpr std::size_t MouseButtonCount = 5;

    void SetKey(std::uint16_t key, bool down) noexcept {
        if (key < KeyCount) pending_keys_[key] = down;
    }
    void SetMouseButton(std::uint8_t button, bool down) noexcept {
        if (button < MouseButtonCount) pending_mouse_[button] = down;
    }
    void AddMouseDelta(float dx, float dy) noexcept { mouse_dx_ += dx; mouse_dy_ += dy; }
    void SetMouseWheel(float delta) noexcept { wheel_ += delta; }
    void SetCursor(float x, float y) noexcept { cursor_x_ = x; cursor_y_ = y; }

    void Update() noexcept {
        for (std::size_t i=0;i<KeyCount;++i) {
            key_pressed_[i]=pending_keys_[i]&&!keys_[i];
            key_released_[i]=!pending_keys_[i]&&keys_[i];
            keys_[i]=pending_keys_[i];
        }
        for (std::size_t i=0;i<MouseButtonCount;++i) {
            mouse_pressed_[i]=pending_mouse_[i]&&!mouse_[i];
            mouse_released_[i]=!pending_mouse_[i]&&mouse_[i];
            mouse_[i]=pending_mouse_[i];
        }
        ++frame_index_;
    }
    void EndFrame() noexcept { mouse_dx_=mouse_dy_=wheel_=0.0f; }

    [[nodiscard]] bool KeyDown(std::uint16_t key) const noexcept { return key<KeyCount&&keys_[key]; }
    [[nodiscard]] bool KeyPressed(std::uint16_t key) const noexcept { return key<KeyCount&&key_pressed_[key]; }
    [[nodiscard]] bool KeyReleased(std::uint16_t key) const noexcept { return key<KeyCount&&key_released_[key]; }
    [[nodiscard]] bool MouseDown(std::uint8_t b) const noexcept { return b<MouseButtonCount&&mouse_[b]; }
    [[nodiscard]] bool MousePressed(std::uint8_t b) const noexcept { return b<MouseButtonCount&&mouse_pressed_[b]; }
    [[nodiscard]] bool MouseReleased(std::uint8_t b) const noexcept { return b<MouseButtonCount&&mouse_released_[b]; }
    [[nodiscard]] float MouseDeltaX() const noexcept { return mouse_dx_; }
    [[nodiscard]] float MouseDeltaY() const noexcept { return mouse_dy_; }
    [[nodiscard]] float MouseWheel() const noexcept { return wheel_; }
    [[nodiscard]] float CursorX() const noexcept { return cursor_x_; }
    [[nodiscard]] float CursorY() const noexcept { return cursor_y_; }
    [[nodiscard]] std::uint64_t FrameIndex() const noexcept { return frame_index_; }

    void BuildGameplayFrame(GameplayInputFrame& out) const noexcept {
#ifdef _WIN32
        constexpr std::uint16_t W='W',S='S',A='A',D='D',SPACE=VK_SPACE,SHIFT=VK_SHIFT,CTRL=VK_CONTROL,E='E';
#else
        constexpr std::uint16_t W='W',S='S',A='A',D='D',SPACE=32,SHIFT=16,CTRL=17,E='E';
#endif
        out.Set(GameplayAction::MoveForward,{KeyPressed(W),KeyDown(W),KeyReleased(W),KeyDown(W)?1.0f:0.0f});
        out.Set(GameplayAction::MoveBackward,{KeyPressed(S),KeyDown(S),KeyReleased(S),KeyDown(S)?1.0f:0.0f});
        out.Set(GameplayAction::MoveLeft,{KeyPressed(A),KeyDown(A),KeyReleased(A),KeyDown(A)?1.0f:0.0f});
        out.Set(GameplayAction::MoveRight,{KeyPressed(D),KeyDown(D),KeyReleased(D),KeyDown(D)?1.0f:0.0f});
        out.Set(GameplayAction::Jump,{KeyPressed(SPACE),KeyDown(SPACE),KeyReleased(SPACE),KeyDown(SPACE)?1.0f:0.0f});
        out.Set(GameplayAction::Sprint,{KeyPressed(SHIFT),KeyDown(SHIFT),KeyReleased(SHIFT),KeyDown(SHIFT)?1.0f:0.0f});
        out.Set(GameplayAction::Crouch,{KeyPressed(CTRL),KeyDown(CTRL),KeyReleased(CTRL),KeyDown(CTRL)?1.0f:0.0f});
        out.Set(GameplayAction::Interact,{KeyPressed(E),KeyDown(E),KeyReleased(E),KeyDown(E)?1.0f:0.0f});
        out.Set(GameplayAction::Fire,{MousePressed(0),MouseDown(0),MouseReleased(0),MouseDown(0)?1.0f:0.0f});
        out.Set(GameplayAction::Aim,{MousePressed(1),MouseDown(1),MouseReleased(1),MouseDown(1)?1.0f:0.0f});
    }

#ifdef _WIN32
    void HandleWin32Message(UINT message, WPARAM wparam, LPARAM lparam) noexcept {
        switch(message) {
        case WM_KEYDOWN: case WM_SYSKEYDOWN: if((lparam&(1LL<<30))==0) SetKey(static_cast<std::uint16_t>(wparam),true); break;
        case WM_KEYUP: case WM_SYSKEYUP: SetKey(static_cast<std::uint16_t>(wparam),false); break;
        case WM_LBUTTONDOWN: SetMouseButton(0,true); break; case WM_LBUTTONUP: SetMouseButton(0,false); break;
        case WM_RBUTTONDOWN: SetMouseButton(1,true); break; case WM_RBUTTONUP: SetMouseButton(1,false); break;
        case WM_MBUTTONDOWN: SetMouseButton(2,true); break; case WM_MBUTTONUP: SetMouseButton(2,false); break;
        case WM_XBUTTONDOWN: SetMouseButton(HIWORD(wparam)==XBUTTON1?3:4,true); break;
        case WM_XBUTTONUP: SetMouseButton(HIWORD(wparam)==XBUTTON1?3:4,false); break;
        case WM_MOUSEMOVE: SetCursor(float(GET_X_LPARAM(lparam)),float(GET_Y_LPARAM(lparam))); break;
        case WM_MOUSEWHEEL: SetMouseWheel(float(GET_WHEEL_DELTA_WPARAM(wparam))/WHEEL_DELTA); break;
        }
    }
#endif
private:
    std::array<bool,KeyCount> pending_keys_{},keys_{},key_pressed_{},key_released_{};
    std::array<bool,MouseButtonCount> pending_mouse_{},mouse_{},mouse_pressed_{},mouse_released_{};
    float mouse_dx_=0,mouse_dy_=0,wheel_=0,cursor_x_=0,cursor_y_=0;
    std::uint64_t frame_index_=0;
};

} // namespace XWe::Input
