#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "Game.hpp"
namespace {
XWe::Game0::Game* g_game = nullptr;
LRESULT CALLBACK GameWindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_SIZE:
        if (g_game && g_game->IsReady()) {
            const UINT width = LOWORD(lparam), height = HIWORD(lparam);
            if (width && height) g_game->Resize(width, height);
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd, message, wparam, lparam);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    constexpr wchar_t kClassName[] = L"XWeGame0Window";
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance = instance; wc.lpfnWndProc = GameWindowProc;
    wc.lpszClassName = kClassName; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&wc)) return 1;
    HWND window = CreateWindowExW(0, kClassName, L"XWe Game 0", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720, nullptr, nullptr, instance, nullptr);
    if (!window) return 2;
    XWe::Game0::Game game; g_game = &game;
    HRESULT hr = game.Initialize(window, 1280, 720);
    if (FAILED(hr)) {
        MessageBoxW(window, L"Could not initialize the DirectX 12 game renderer.",
                    L"XWe Game 0", MB_ICONERROR | MB_OK);
        g_game = nullptr; return 3;
    }
    ShowWindow(window, show_command);
    MSG message{}; bool running = true;
    while (running) {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&message); DispatchMessageW(&message);
        }
        if (!running) break;
        hr = game.Tick();
        if (FAILED(hr)) { OutputDebugStringW(L"[XWe Game 0] Frame failed.\n"); running = false; }
    }
    game.Shutdown(); g_game = nullptr;
    return static_cast<int>(message.wParam);
}
