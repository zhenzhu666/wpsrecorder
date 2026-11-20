#pragma once
#include "options.h"
#include <QtGui/QImage>
#include <functional>
#include <memory>

namespace winrt::Windows::Graphics::Capture { struct GraphicsCaptureItem; }

namespace wpsrecorder {
QString validatePrimaryPickerSelection(QSize selected, QSize primary, int matches, bool isWindow);

class VideoCapture {
public:
    explicit VideoCapture(bool interactive = false);
    ~VideoCapture();
    QString openTarget(const RecordingOptions& options, bool picker,
                       const std::function<QString()>& afterConsent = {});
    bool targetMinimized() const;
    bool targetClosed() const;
    bool usesDesktopDuplication() const;
    QString openTestWindow(quintptr hwnd);
    QString openAuthorizedItem(const winrt::Windows::Graphics::Capture::GraphicsCaptureItem& item);
    // A null image with no error means WGC has not delivered a new frame.
    QString poll(QImage& image);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
