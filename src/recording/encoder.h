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
    QString open(const RecordingOptions& options, qint64 testWriteLimit = -1);
    QString write(const QImage& image);
    QString writeAudio(const float* samples, int frames);
    QString finish(bool publish = true);
    int audioFrameSize() const { return audioBlockSize_; }
    qint64 framesWritten() const { return framesWritten_; }
private:
    QString openVideo(const RecordingOptions& options, AVCodecID codec);
    QString openAudio(AVCodecID codec);
    QString encode(AVCodecContext* codec, AVFrame* frame, bool audio);
    MediaMuxer muxer_;
    int audioBlockSize_ = 0;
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
