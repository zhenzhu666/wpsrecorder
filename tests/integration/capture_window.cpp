#include <windows.h>
#include <audioclient.h>
#include <dwmapi.h>
#include <ks.h>
#include <ksmedia.h>
#include <mmdeviceapi.h>
#include <initializer_list>
#include <mmsystem.h>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <winrt/base.h>

namespace {
std::wstring cueFile;
ULONGLONG cueUntil = 0;

UINT64 qpc100ns() {
    LARGE_INTEGER counter{}, frequency{};
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return UINT64(double(counter.QuadPart) * 10000000 / frequency.QuadPart);
}

void measureCue(HWND window) {
    winrt::com_ptr<IMMDeviceEnumerator> enumerator;
    winrt::check_hresult(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                          IID_PPV_ARGS(enumerator.put())));
    winrt::com_ptr<IMMDevice> endpoint;
    winrt::check_hresult(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, endpoint.put()));
    winrt::com_ptr<IAudioClient> client;
    winrt::check_hresult(endpoint->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr, client.put_void()));
    WAVEFORMATEX* raw = nullptr;
    winrt::check_hresult(client->GetMixFormat(&raw));
    const std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> format(raw, CoTaskMemFree);
    const bool floatMix = raw->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
        (raw->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
         raw->cbSize >= sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX) &&
         reinterpret_cast<WAVEFORMATEXTENSIBLE*>(raw)->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
    // shortcut: the test reference supports float endpoints; extend it when a PCM-only test host is needed.
    winrt::check_bool(floatMix && raw->wBitsPerSample == 32 && raw->nChannels && raw->nSamplesPerSec &&
                      raw->nBlockAlign == raw->nChannels * sizeof(float));
    winrt::check_hresult(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK,
                                            2000000, 0, raw, nullptr));
    winrt::com_ptr<IAudioCaptureClient> reader;
    winrt::check_hresult(client->GetService(IID_PPV_ARGS(reader.put())));
    winrt::check_hresult(client->Start());

    const auto before = qpc100ns();
    cueUntil = GetTickCount64() + 250;
    InvalidateRect(window, nullptr, FALSE);
    UpdateWindow(window);
    winrt::check_hresult(DwmFlush());
    const auto after = qpc100ns();
    winrt::check_bool(PlaySoundW(cueFile.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT));
    UINT64 onset = 0;
    while (!onset && qpc100ns() - after < 12000000) {
        UINT32 frames = 0;
        winrt::check_hresult(reader->GetNextPacketSize(&frames));
        if (!frames) {
            Sleep(2);
            continue;
        }
        BYTE* data = nullptr;
        DWORD flags = 0;
        UINT64 first = 0;
        winrt::check_hresult(reader->GetBuffer(&data, &frames, &flags, nullptr, &first));
        if (!(flags & (AUDCLNT_BUFFERFLAGS_SILENT | AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR))) {
            const auto* samples = reinterpret_cast<const float*>(data);
            for (UINT32 i = 0; i < frames && !onset; ++i) {
                const auto timestamp = first + UINT64(i) * 10000000 / raw->nSamplesPerSec;
                if (timestamp < after) continue;
                for (WORD channel = 0; channel < raw->nChannels; ++channel) {
                    if (std::abs(samples[i * raw->nChannels + channel]) <= 0.04f) continue;
                    onset = timestamp;
                    break;
                }
            }
        }
        if (frames) winrt::check_hresult(reader->ReleaseBuffer(frames));
    }
    winrt::check_hresult(client->Stop());
    std::cout << "cue_reference " << before << ' ' << after << ' ' << onset << std::endl;
}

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
    if (GetPropW(window, L"T009Fullscreen")) {
        const int shift = (phase / 90 % 2) * bounds.right / 2;
        const RECT panel{shift + bounds.right / 16, bounds.bottom / 9,
                         shift + bounds.right * 7 / 16, bounds.bottom / 3};
        FillRect(dc, &panel, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        for (int row = 0; row < 4; ++row) {
            RECT line{panel.left + 8, panel.top + (int(phase % 48) + row * 48) * (panel.bottom - panel.top) / 192,
                      panel.right - 8, panel.bottom};
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            DrawTextW(dc, L"Synthetic scrolling content", -1, &line, DT_SINGLELINE | DT_NOPREFIX);
        }
        const HBRUSH sentinel = CreateSolidBrush(RGB(249, 239, 37));
        for (const LONG x : {24L, bounds.right - 24}) {
            for (const LONG y : {24L, bounds.bottom - 24}) {
                const RECT badge{x - 8, y - 8, x + 8, y + 8};
                FillRect(dc, &badge, sentinel);
            }
        }
        DeleteObject(sentinel);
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
            try {
                measureCue(window);
            } catch (const winrt::hresult_error& error) {
                std::cout << "cue_reference_error " << std::hex << static_cast<unsigned long>(error.code().value)
                          << std::dec << std::endl;
            }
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
        if (GetPropW(window, L"T009Fullscreen")) {
            RECT client{};
            GetClientRect(window, &client);
            const int w = client.right;
            const int h = client.bottom;
            // Keep the corner markers visible while a desktop capture samples the repaint.
            const RECT bands[]{{w / 8, 0, w - w / 8, h / 8},
                               {0, h / 8, w, h - h / 8},
                               {w / 8, h - h / 8, w - w / 8, h}};
            for (const auto& band : bands) FillRect(dc, &band, brush);
            for (const int x : {0, w - w / 8}) {
                for (const int y : {0, h - h / 8}) {
                    const RECT marker{x, y, x + w / 8, y + h / 8};
                    FillRect(dc, &marker, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
                }
            }
        } else {
            FillRect(dc, &paint.rcPaint, brush);
        }
        DeleteObject(brush);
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
