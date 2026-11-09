#include "recording/encoder.h"
#include "recording/video_capture.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QTextStream>
#include <QtCore/QThread>

#include <windows.h>

#include <shobjidl_core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>

HWND showCaptureWindow(bool borderless);

namespace {
using namespace winrt::Windows::Graphics::Capture;
using winrt::Windows::Foundation::AsyncStatus;

QString openPicker(HWND window, wpsrecorder::VideoCapture& capture) {
    try {
        GraphicsCapturePicker picker;
        winrt::check_hresult(picker.as<IInitializeWithWindow>()->Initialize(window));
        if (MessageBoxW(window, L"Click OK, then choose only the wpsrecorder synthetic capture fixture window.",
                L"T009 synthetic window recording", MB_OKCANCEL | MB_SETFOREGROUND) != IDOK)
            return "Synthetic window capture not requested";
        SetForegroundWindow(window);
        auto operation = picker.PickSingleItemAsync();
        QElapsedTimer deadline;
        deadline.start();
        while (operation.Status() == AsyncStatus::Started && deadline.elapsed() < 90000 && IsWindow(window)) {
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
        if (item.DisplayName() != L"wpsrecorder synthetic capture fixture" || size.Width != 320 || size.Height != 240)
            return "Selected target does not match the synthetic fixture";
        return capture.openAuthorizedItem(item);
    } catch (const winrt::hresult_error& error) {
        return QString("Windows capture picker failed (0x%1)").arg(static_cast<quint32>(error.code().value), 8, 16, QChar('0'));
    }
}

bool isSyntheticFrame(const QImage& frame) {
    if (frame.size() != QSize(320, 240)) return false;
    const QRgb expected = frame.pixel(0, 0) | 0xff000000;
    if (expected != qRgb(210, 35, 30) && expected != qRgb(25, 205, 45)) return false;
    for (int y = 0; y < frame.height(); ++y) {
        const auto* row = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
        for (int x = 0; x < frame.width(); ++x)
            if ((row[x] | 0xff000000) != expected) return false;
    }
    return true;
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    const bool picker = args.size() == 3 && args[1] == "--picker";
    if (args.size() != 2 && !picker) return 2;
    if (picker) {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
    const HWND window = showCaptureWindow(picker);
    if (!window) {
        QTextStream(stderr) << "Cannot create the synthetic capture window" << Qt::endl;
        return 2;
    }
    wpsrecorder::RecordingOptions options;
    options.output = args.last();
    options.width = 320;
    options.height = 240;
    options.fps = 15;
    wpsrecorder::VideoCapture capture;
    wpsrecorder::VideoWriter writer;
    QString error = picker ? openPicker(window, capture) : capture.openTestWindow(reinterpret_cast<quintptr>(window));
    if (error.isEmpty()) error = writer.open(options);
    QElapsedTimer timeout;
    timeout.start();
    int frames = 0;
    while (error.isEmpty() && frames < 30 && timeout.elapsed() < 8000) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
        QImage image;
        error = capture.poll(image);
        if (error.isEmpty() && !image.isNull()) {
            if (picker && !isSyntheticFrame(image)) {
                error = "Captured frame does not match the synthetic fixture";
                break;
            }
            error = writer.write(image);
            ++frames;
        }
        QThread::msleep(65);
    }
    if (error.isEmpty() && frames < 30) error = "Timed out waiting for 30 WGC frames";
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
