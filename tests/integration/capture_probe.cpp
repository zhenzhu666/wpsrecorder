#include "recording/encoder.h"
#include "recording/video_capture.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QTextStream>
#include <QtCore/QThread>

#include <windows.h>

HWND showCaptureWindow();

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() != 2) return 2;
    const HWND window = showCaptureWindow();
    if (!window) {
        QTextStream(stderr) << "Cannot create the synthetic capture window" << Qt::endl;
        return 2;
    }
    wpsrecorder::RecordingOptions options;
    options.output = args[1];
    options.width = 320;
    options.height = 240;
    options.fps = 15;
    wpsrecorder::VideoCapture capture;
    wpsrecorder::VideoWriter writer;
    QString error = capture.openTestWindow(reinterpret_cast<quintptr>(window));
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
