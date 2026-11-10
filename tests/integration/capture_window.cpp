#include <windows.h>
#include <dwmapi.h>
#include <initializer_list>
#include <mmsystem.h>
#include <string>

namespace {
std::wstring cueFile;
ULONGLONG cueUntil = 0;

void paintSoak(HWND window, HDC dc) {
    RECT bounds{};
    GetClientRect(window, &bounds);
    const auto tick = GetTickCount64();
    const auto phase = unsigned(tick / 33);
    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 16; ++x) {
            const RECT tile{x * bounds.right / 16, y * bounds.bottom / 9,
                            (x + 1) * bounds.right / 16, (y + 1) * bounds.bottom / 9};
            const HBRUSH brush = CreateSolidBrush(RGB((phase + x * 29 + y * 13) % 200,
                (phase * 2 + x * 7 + y * 19) % 210, (phase * 3 + x * 17 + y * 31) % 220));
            FillRect(dc, &tile, brush);
            DeleteObject(brush);
        }
    }
    const RECT marker{bounds.right * 7 / 16, bounds.bottom * 7 / 16,
                      bounds.right * 9 / 16, bounds.bottom * 9 / 16};
    const COLORREF color = tick < cueUntil ? RGB(255, 255, 255) :
        tick / 200 % 2 ? RGB(210, 35, 30) : RGB(25, 205, 45);
    const HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &marker, brush);
    DeleteObject(brush);
}

LRESULT CALLBACK paint(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_KEYDOWN:
        if (wparam == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_APP + 24:
        if (!cueFile.empty()) {
            cueUntil = GetTickCount64() + 250;
            InvalidateRect(window, nullptr, FALSE);
            UpdateWindow(window);
            PlaySoundW(cueFile.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
            return 0;
        }
        break;
    case WM_TIMER:
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        const HDC dc = BeginPaint(window, &paint);
        if (!cueFile.empty()) {
            paintSoak(window, dc);
            EndPaint(window, &paint);
            return 0;
        }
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

void enableSoakFixture(const wchar_t* path) { cueFile = path; }

HWND showCaptureWindow(bool borderless) {
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW type{};
    type.hInstance = instance;
    type.lpfnWndProc = paint;
    type.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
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
