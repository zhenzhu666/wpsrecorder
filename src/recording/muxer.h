#pragma once
#include <QtCore/QFile>
#include <memory>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

namespace wpsrecorder {
QString ffmpegError(const char* operation, int result);

class MediaMuxer {
public:
    MediaMuxer() = default;
    ~MediaMuxer();
    MediaMuxer(const MediaMuxer&) = delete;
    MediaMuxer& operator=(const MediaMuxer&) = delete;
    QString open(const QString& path, const char* container, const AVCodecContext* video,
                 const AVCodecContext* audio);
    QString write(AVPacket* packet, AVRational timeBase, bool audio = false);
    QString finish();
private:
    AVFormatContext* format_ = nullptr;
    AVIOContext* io_ = nullptr;
    AVStream* video_ = nullptr;
    AVStream* audio_ = nullptr;
    std::unique_ptr<QFile> file_;
};
}
