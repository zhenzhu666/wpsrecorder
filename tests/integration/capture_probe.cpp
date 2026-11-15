#include "recording/encoder.h"
#include "recording/video_capture.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QTextStream>
#include <QtCore/QThread>

#include <windows.h>
#include <dwmapi.h>

#include <shobjidl_core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>

HWND showCaptureWindow(bool borderless);
void enableSoakFixture(const wchar_t* path);

namespace {
using namespace winrt::Windows::Graphics::Capture;
using winrt::Windows::Foundation::AsyncStatus;

bool fixtureInFront(HWND window, const RECT& area) {
    RECT bounds{};
    return GetForegroundWindow() == window && GetWindowRect(window, &bounds) && EqualRect(&bounds, &area);
}

bool coverDisplay(HWND window, const RECT& area, HWND order) {
    if (!SetPropW(window, L"T009Fullscreen", reinterpret_cast<HANDLE>(1)) ||
        !SetWindowPos(window, order, area.left, area.top, area.right - area.left, area.bottom - area.top,
                      SWP_SHOWWINDOW)) return false;
    SetForegroundWindow(window);
    InvalidateRect(window, nullptr, FALSE);
    UpdateWindow(window);
    DwmFlush();
    return true;
}

QString openPicker(HWND window, wpsrecorder::VideoCapture& capture, const RECT* display, QSize& sourceSize) {
    try {
        if (display) SetWindowTextW(window, L"T009 fullscreen display fixture");
        GraphicsCapturePicker picker;
        winrt::check_hresult(picker.as<IInitializeWithWindow>()->Initialize(window));
        const auto instructions = display
            ? L"Proceed only on a clean test desktop. In the Windows picker, select the entire display."
            : L"Click OK, then choose only the wpsrecorder synthetic capture fixture window.";
        QElapsedTimer deadline;
        deadline.start();
        if (MessageBoxW(window, instructions,
                display ? L"T009 fullscreen display recording" : L"T009 synthetic window recording", MB_OKCANCEL | MB_SETFOREGROUND) != IDOK)
            return "Synthetic window capture not requested";
        SetForegroundWindow(window);
        if (deadline.elapsed() >= 110000) return "Synthetic capture request expired";
        auto operation = picker.PickSingleItemAsync();
        while (operation.Status() == AsyncStatus::Started && deadline.elapsed() < 110000 && IsWindow(window)) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
        }
        if (operation.Status() == AsyncStatus::Started) {
            operation.Cancel();
            return "Timed out waiting for a synthetic window selection";
        }
        const auto item = operation.GetResults();
        if (!item) return "No capture target selected";
        const auto size = item.Size();
        const bool fixtureTitle = item.DisplayName() == L"wpsrecorder synthetic capture fixture";
        QTextStream(stdout) << "Selected size=" << size.Width << "x" << size.Height
                            << "; fixture_title_matches=" << fixtureTitle << Qt::endl;
        if (display) {
            if (size.Width != display->right - display->left || size.Height != display->bottom - display->top)
                return "Selected target does not match the single display";
            if (!coverDisplay(window, *display, HWND_TOPMOST))
                return "Cannot cover the display with the synthetic fixture";
            if (!fixtureInFront(window, *display)) return "Synthetic fixture is not foreground and full screen";
        } else {
            RECT bounds{};
            const bool validBounds = SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS,
                &bounds, sizeof(bounds)));
            if (validBounds)
                QTextStream(stdout) << "Synthetic visible size=" << bounds.right - bounds.left << "x"
                                    << bounds.bottom - bounds.top << Qt::endl;
            if (!fixtureTitle || !validBounds || size.Width != bounds.right - bounds.left ||
                size.Height != bounds.bottom - bounds.top)
                return "Selected target does not match the synthetic fixture";
        }
        sourceSize = QSize(size.Width, size.Height);
        return capture.openAuthorizedItem(item);
    } catch (const winrt::hresult_error& error) {
        return QString("Windows capture picker failed (0x%1)").arg(static_cast<quint32>(error.code().value), 8, 16, QChar('0'));
    }
}

bool isSyntheticFrame(const QImage& frame, const QSize& size, bool corners) {
    if (frame.size() != size) return false;
    const QRgb expected = frame.pixel(size.width() / 2, size.height() / 2) | 0xff000000;
    if (expected != qRgb(210, 35, 30) && expected != qRgb(25, 205, 45)) return false;
    for (int y = 0; y < frame.height(); ++y) {
        const auto* row = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
        const bool edgeRow = y < size.height() / 8 || y >= size.height() - size.height() / 8;
        for (int x = 0; x < frame.width(); ++x) {
            const bool edgeColumn = x < size.width() / 8 || x >= size.width() - size.width() / 8;
            const QRgb pixel = corners && edgeRow && edgeColumn ? qRgb(255, 255, 255) : expected;
            if ((row[x] | 0xff000000) != pixel) return false;
        }
    }
    return true;
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    const bool checkCoverage = args.size() == 2 && args[1] == "--fixture-display-check";
    const bool fixtureRegion = checkCoverage || (args.size() == 2 && args[1] == "--fixture-region");
    const bool fixtureDisplay = fixtureRegion || (args.size() == 2 && args[1] == "--fixture-display");
    const bool fixtureWindow = args.size() == 2 && args[1] == "--fixture-window";
    const bool soakDisplay = args.size() == 3 && args[1] == "--fixture-soak-display";
    const bool fixtureSoak = soakDisplay || (args.size() == 3 && args[1] == "--fixture-soak");
    const bool fixtureOnly = fixtureDisplay || fixtureWindow || fixtureSoak;
    const bool fullscreen = fixtureDisplay || soakDisplay || (args.size() == 3 && args[1] == "--picker-display");
    const bool picker = fullscreen || (args.size() == 3 && args[1] == "--picker");
    if (args.size() != 2 && !picker && !fixtureSoak) return 2;
    if (picker || fixtureOnly) {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (fullscreen && (GetSystemMetrics(SM_CMONITORS) != 1 ||
        !GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &monitor))) {
        QTextStream(stderr) << "This synthetic fullscreen test requires exactly one display" << Qt::endl;
        return 2;
    }
    const RECT* display = fullscreen ? &monitor.rcMonitor : nullptr;
    QSize sourceSize = display ? QSize(display->right - display->left, display->bottom - display->top)
                                     : QSize(320, 240);
    if (fixtureSoak) enableSoakFixture(reinterpret_cast<LPCWSTR>(args[2].utf16()));
    const HWND window = showCaptureWindow(picker || fixtureWindow || fixtureSoak);
    if (!window) {
        QTextStream(stderr) << "Cannot create the synthetic capture window" << Qt::endl;
        return 2;
    }
    if (fixtureOnly) {
        if (fixtureDisplay) {
            SetWindowTextW(window, L"T009 CLI fullscreen synthetic fixture");
            if (!coverDisplay(window, *display, fixtureRegion ? HWND_TOPMOST : HWND_TOP)) return 2;
            if (checkCoverage) {
                const POINT point{display->left + 100, display->top + 100};
                const auto module = GetModuleHandleW(nullptr);
                const HWND behind = CreateWindowExW(0, L"WpsRecorderSyntheticCapture", L"Other synthetic window",
                    WS_POPUP | WS_VISIBLE, point.x - 20, point.y - 20, 80, 80,
                    nullptr, nullptr, module, nullptr);
                const HWND consent = CreateWindowExW(WS_EX_TOPMOST, L"WpsRecorderSyntheticCapture", L"Synthetic consent window",
                    WS_POPUP | WS_VISIBLE, point.x - 20, point.y - 20, 80, 80,
                    nullptr, nullptr, module, nullptr);
                const bool consentVisible = consent && WindowFromPoint(point) == consent;
                if (consent) DestroyWindow(consent);
                const bool covered = WindowFromPoint(point) == window;
                if (behind) DestroyWindow(behind);
                if (!behind || !consentVisible || !covered) {
                    QTextStream(stderr) << "Coverage check failed: consent_visible=" << consentVisible
                                        << " fixture_exposed=" << covered << Qt::endl;
                    return 1;
                }
                return 0;
            }
            if (fixtureRegion) QTextStream(stdout) << reinterpret_cast<quintptr>(window) << Qt::endl;
            else QTextStream(stdout) << "fixture_ready" << Qt::endl;
        } else if (fixtureSoak) {
            MONITORINFO primary{sizeof(MONITORINFO)};
            if (!GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &primary)) return 2;
            const auto rect = primary.rcMonitor;
            SetWindowTextW(window, L"wpsrecorder Phase 8 synthetic stability window");
            if (soakDisplay) {
                if (!coverDisplay(window, *display, HWND_TOPMOST)) return 2;
            } else if (!SetWindowPos(window, HWND_TOP, rect.left, rect.top,
                qMin<LONG>(1920, rect.right - rect.left), qMin<LONG>(1080, rect.bottom - rect.top), SWP_SHOWWINDOW)) {
                return 2;
            }
            UpdateWindow(window);
            DwmFlush();
            RECT bounds{};
            if (!GetWindowRect(window, &bounds)) return 2;
            QTextStream(stdout) << reinterpret_cast<quintptr>(window) << " "
                << bounds.right - bounds.left << " " << bounds.bottom - bounds.top << Qt::endl;
        } else {
            SetWindowTextW(window, L"wpsrecorder Phase 5 synthetic window");
            QTextStream(stdout) << reinterpret_cast<quintptr>(window) << Qt::endl;
        }
        QElapsedTimer deadline;
        deadline.start();
        while (IsWindow(window) && deadline.elapsed() < (fixtureSoak ? 720000 : 150000)) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 30, QS_ALLINPUT);
        }
        return 0;
    }
    wpsrecorder::RecordingOptions options;
    options.output = args.last();
    options.width = fullscreen ? 1280 : 320;
    options.height = fullscreen ? 720 : 240;
    options.fps = 15;
    wpsrecorder::VideoCapture capture;
    wpsrecorder::VideoWriter writer;
    QString error = picker ? openPicker(window, capture, display, sourceSize) : capture.openTestWindow(reinterpret_cast<quintptr>(window));
    if (error.isEmpty()) error = writer.open(options);
    QElapsedTimer timeout;
    timeout.start();
    int frames = 0;
    const int required = fullscreen ? 90 : 30;
    while (error.isEmpty() && frames < required && timeout.elapsed() < (fullscreen ? 12000 : 8000)) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
        QImage image;
        if (display && !fixtureInFront(window, *display)) {
            error = "Synthetic fullscreen fixture lost focus or coverage";
            break;
        }
        error = capture.poll(image);
        if (error.isEmpty() && !image.isNull()) {
            if (picker && !isSyntheticFrame(image, sourceSize, fullscreen)) {
                error = "Captured frame does not match the synthetic fixture";
                break;
            }
            error = writer.write(image);
            ++frames;
        }
        QThread::msleep(65);
    }
    if (error.isEmpty() && frames < required) error = "Timed out waiting for the requested WGC frames";
    if (error.isEmpty()) error = writer.finish();
    if (error.isEmpty()) return 0;
    wchar_t station[128]{};
    wchar_t desktop[128]{};
    wchar_t inputDesktop[128]{};
    if (const HDESK input = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS)) {
        GetUserObjectInformationW(input, UOI_NAME, inputDesktop, sizeof(inputDesktop), nullptr);
        CloseDesktop(input);
    }
    GetUserObjectInformationW(GetProcessWindowStation(), UOI_NAME, station, sizeof(station), nullptr);
    GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, desktop, sizeof(desktop), nullptr);
    QTextStream(stderr) << error << " [station=" << QString::fromWCharArray(station)
                        << ", desktop=" << QString::fromWCharArray(desktop)
                        << ", input=" << QString::fromWCharArray(inputDesktop) << "]" << Qt::endl;
    return 1;
}
