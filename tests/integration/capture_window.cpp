#include <windows.h>
#include <dwmapi.h>
#include <initializer_list>

namespace {
LRESULT CALLBACK paint(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_KEYDOWN:
        if (wparam == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_TIMER:
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(window, &paint);
        const auto color = GetTickCount64() / 200 % 2 ? RGB(210, 35, 30) : RGB(25, 205, 45);
        const HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &paint.rcPaint, brush);
        DeleteObject(brush);
        if (GetPropW(window, L"T009Fullscreen")) {
            RECT client{};
            GetClientRect(window, &client);
            const int w = client.right;
            const int h = client.bottom;
            for (const int x : {0, w - w / 8}) {
                for (const int y : {0, h - h / 8}) {
                    const RECT marker{x, y, x + w / 8, y + h / 8};
                    FillRect(dc, &marker, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
                }
            }
        }
        EndPaint(window, &paint);
        return 0;
    }

    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}
}

HWND showCaptureWindow(bool borderless) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW type{};
    type.hInstance = instance;
    type.lpfnWndProc = paint;
    type.lpszClassName = L"WpsRecorderSyntheticCapture";
    if (!RegisterClassW(&type)) return nullptr;
    const DWORD style = borderless ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    RECT size{0, 0, 320, 240};
    if (!AdjustWindowRect(&size, style, FALSE)) return nullptr;
    const HWND window = CreateWindowExW(borderless ? 0 : WS_EX_NOACTIVATE,
        type.lpszClassName, L"wpsrecorder synthetic capture fixture", style,
        80, 80, size.right - size.left, size.bottom - size.top, nullptr, nullptr, instance, nullptr);
    if (!window || !SetTimer(window, 1, 30, nullptr)) return nullptr;
    ShowWindow(window, borderless ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
    UpdateWindow(window);
    DwmFlush();
    return IsWindowVisible(window) ? window : nullptr;
}
