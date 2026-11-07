#pragma once
#include <QtCore/QFile>
#include <memory>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

namespace wpsrecorder {
QString ffmpegError(const char* operation, int result);

class Mp4Muxer {
public:
    Mp4Muxer() = default;
    ~Mp4Muxer();
    Mp4Muxer(const Mp4Muxer&) = delete;
    Mp4Muxer& operator=(const Mp4Muxer&) = delete;
    QString open(const QString& path, const AVCodecContext& codec);
    QString write(AVPacket* packet, AVRational timeBase);
    QString finish();
private:
    AVFormatContext* format_ = nullptr;
    AVIOContext* io_ = nullptr;
    AVStream* stream_ = nullptr;
    std::unique_ptr<QFile> file_;
};
}
