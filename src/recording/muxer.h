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
                 const AVCodecContext* audio, qint64 testWriteLimit);
    QString write(AVPacket* packet, AVRational timeBase, bool audio = false);
    QString finish(bool publish);
private:
    static int writeFile(void* opaque, const uint8_t* bytes, int size);
    static int64_t seekFile(void* opaque, int64_t offset, int whence);
    QString destination_;
    qint64 testWriteRemaining_ = -1;
    int64_t nextFlushSecond_ = 1;
    AVFormatContext* format_ = nullptr;
    AVIOContext* io_ = nullptr;
    AVStream* video_ = nullptr;
    AVStream* audio_ = nullptr;
    std::unique_ptr<QFile> file_;
};
}
