#pragma once
#include <QtCore/QString>
#include <functional>
#include <memory>

namespace wpsrecorder {
class AudioCapture {
public:
    AudioCapture();
    ~AudioCapture();
    QString open(bool loopback);
    QString start();
    QString pause();
    QString drain(const std::function<void(qint64, const float*, int)>& packet);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
