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
    QString writeAudio(const float* samples, int frames);
    QString finish();
    int audioFrameSize() const { return audioCodec_ ? audioCodec_->frame_size : 0; }
    qint64 framesWritten() const { return framesWritten_; }
private:
    QString openAudio();
    QString encode(AVCodecContext* codec, AVFrame* frame, bool audio);
    Mp4Muxer muxer_;
    AVCodecContext* codec_ = nullptr;
    AVFrame* frame_ = nullptr;
    AVCodecContext* audioCodec_ = nullptr;
    AVFrame* audioFrame_ = nullptr;
    qint64 audioPts_ = 0;
    AVPacket* packet_ = nullptr;
    SwsContext* scaler_ = nullptr;
    qint64 nextPts_ = 0;
    qint64 framesWritten_ = 0;
};
}
