#include "muxer.h"
#include "support/output_file.h"
#include <limits>

namespace wpsrecorder {
int MediaMuxer::writeFile(void* opaque, const uint8_t* bytes, int size) {
    auto& muxer = *static_cast<MediaMuxer*>(opaque);
    if (muxer.testWriteRemaining_ >= 0) {
        if (size > muxer.testWriteRemaining_) return AVERROR(ENOSPC);
        muxer.testWriteRemaining_ -= size;
    }
    return muxer.file_->write(reinterpret_cast<const char*>(bytes), size) == size ? size : AVERROR(EIO);
}

int64_t MediaMuxer::seekFile(void* opaque, int64_t offset, int whence) {
    auto& file = *static_cast<MediaMuxer*>(opaque)->file_;
    whence &= ~AVSEEK_FORCE;
    if (whence == AVSEEK_SIZE) return file.size();
    int64_t base = 0;
    if (whence == SEEK_CUR) base = file.pos();
    else if (whence == SEEK_END) base = file.size();
    else if (whence != SEEK_SET) return AVERROR(EINVAL);
    if (base < 0 || offset < -base || offset > std::numeric_limits<int64_t>::max() - base)
        return AVERROR(EINVAL);
    return file.seek(base + offset) ? file.pos() : AVERROR(EIO);
}

QString ffmpegError(const char* operation, int result) {
    char description[AV_ERROR_MAX_STRING_SIZE]{};
    av_strerror(result, description, sizeof(description));
    return QString("%1: %2").arg(QString::fromLatin1(operation), QString::fromUtf8(description));
}

MediaMuxer::~MediaMuxer() {
    avformat_free_context(format_);
    if (io_) {
        av_freep(&io_->buffer);
        avio_context_free(&io_);
    }
}

QString MediaMuxer::open(const QString& path, const char* container, const AVCodecContext* video,
                         const AVCodecContext* audio, qint64 testWriteLimit) {
    destination_ = path;
    testWriteRemaining_ = testWriteLimit;
    int result = avformat_alloc_output_context2(&format_, nullptr, container, nullptr);
    if (result < 0) return ffmpegError("Create media muxer", result);
    const auto addStream = [&](const AVCodecContext& codec, AVStream*& stream) {
        stream = avformat_new_stream(format_, nullptr);
        if (!stream) return AVERROR(ENOMEM);
        stream->time_base = codec.time_base;
        stream->avg_frame_rate = codec.framerate;
        return avcodec_parameters_from_context(stream->codecpar, &codec);
    };
    if (video) {
        result = addStream(*video, video_);
        if (result < 0) return ffmpegError("Create video stream", result);
    }
    if (audio) {
        result = addStream(*audio, audio_);
        if (result < 0) return ffmpegError("Create media audio stream", result);
    }
    constexpr int bufferSize = 32 * 1024;
    auto buffer = static_cast<uint8_t*>(av_malloc(bufferSize));
    if (!buffer) return "Cannot allocate media I/O buffer";
    io_ = avio_alloc_context(buffer, bufferSize, 1, this, nullptr, writeFile, seekFile);
    if (!io_) {
        av_free(buffer);
        return "Cannot allocate media I/O context";
    }
    QString error;
    const QString partial = partialOutputPath(path);
    file_ = createOutputFile(partial, error);
    if (!file_) return "Cannot open partial file " + partial + ": " + error +
                       ". Choose a writable folder and a new filename.";
    // Keep the exclusive partial file open from creation through the trailer.
    format_->pb = io_;
    format_->flags |= AVFMT_FLAG_CUSTOM_IO;
    result = avformat_write_header(format_, nullptr);
    if (result >= 0) return {};
    file_->remove();
    return ffmpegError("Write media header", result);
}

QString MediaMuxer::write(AVPacket* packet, AVRational timeBase, bool audio) {
    const auto* stream = audio ? audio_ : video_;
    av_packet_rescale_ts(packet, timeBase, stream->time_base);
    packet->stream_index = stream->index;
    const auto timestamp = packet->dts;
    const int result = av_interleaved_write_frame(format_, packet);
    if (result < 0) return ffmpegError("Write media packet", result);
    if (!audio && timestamp != AV_NOPTS_VALUE &&
        av_compare_ts(timestamp, stream->time_base, nextFlushSecond_, AVRational{1, 1}) >= 0) {
        ++nextFlushSecond_;
        avio_flush(io_);
        if (!file_->flush()) return file_->errorString();
    }
    return io_->error < 0 ? ffmpegError("Write media file", io_->error) : QString();
}

QString MediaMuxer::finish(bool publish) {
    const int result = av_write_trailer(format_);
    avio_flush(io_);
    if (result < 0) return ffmpegError("Write media trailer", result);
    if (io_->error < 0) return ffmpegError("Flush media output", io_->error);
    if (!file_->flush()) return file_->errorString();
    file_->close();
    if (file_->error() != QFileDevice::NoError) return file_->errorString();
    return publish ? publishOutputFile(*file_, destination_) : QString();
}
}
