#pragma once
#include <QtCore/QRect>
#include <QtCore/QString>
#include <optional>

namespace wpsrecorder {
constexpr int maxVideoBitrateKbps = 1000000;

struct RecordingOptions {
    QString target = "display";
    int displayIndex = 0;
    quintptr windowId = 0;
    QRect region;
    QString output;
    int width = 1920;
    int height = 1080;
    double fps = 30;
    std::optional<double> bitrateKbps;
    std::optional<double> durationSeconds;
    QString audio = "none";
    QString container = "mp4";
    int countdownSeconds = 0;
};
QString validateCaptureTarget(const RecordingOptions& options);
QString validateOptions(const RecordingOptions& options);
}
