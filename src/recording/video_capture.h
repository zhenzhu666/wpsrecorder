#pragma once
#include <QtGui/QImage>
#include <memory>

namespace wpsrecorder {
class VideoCapture {
public:
    VideoCapture();
    ~VideoCapture();
    QString openDisplay();
    QString openTestWindow(quintptr hwnd);
    // A null image with no error means WGC has not delivered a new frame.
    QString poll(QImage& image);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
