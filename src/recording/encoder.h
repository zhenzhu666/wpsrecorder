#pragma once
#include "muxer.h"
#include "options.h"
#include <QtGui/QImage>

extern "C" {
#include <libswscale/swscale.h>
}

namespace wpsrecorder {
class VideoWriter {
public:
    VideoWriter() = default;
    ~VideoWriter();
    VideoWriter(const VideoWriter&) = delete;
    VideoWriter& operator=(const VideoWriter&) = delete;
    QString open(const RecordingOptions& options);
    QString write(const QImage& image);
    QString finish();
    qint64 framesWritten() const { return framesWritten_; }
private:
    QString encode(AVFrame* frame);
    Mp4Muxer muxer_;
    AVCodecContext* codec_ = nullptr;
    AVFrame* frame_ = nullptr;
    AVPacket* packet_ = nullptr;
    SwsContext* scaler_ = nullptr;
    qint64 nextPts_ = 0;
    qint64 framesWritten_ = 0;
};
}
