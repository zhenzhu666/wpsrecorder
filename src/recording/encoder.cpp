#include "encoder.h"

extern "C" {
#include <libavutil/opt.h>
}

namespace wpsrecorder {
VideoWriter::~VideoWriter() {
    sws_freeContext(scaler_);
    av_packet_free(&packet_);
    av_frame_free(&frame_);
    avcodec_free_context(&codec_);
}

QString VideoWriter::open(const RecordingOptions& options) {
    if (const QString error = validateOptions(options); !error.isEmpty()) return error;
    if (options.container != "mp4" || options.audio != "none") return "Phase 3 supports video-only MP4";
    if (options.fps < 1 || options.fps > 240 || options.bitrateKbps.value_or(0) > 1000000)
        return "Frame rate or bitrate is outside the MP4 encoder range";
    const AVCodec* encoder = avcodec_find_encoder_by_name("libx264");
    if (!encoder) return "FFmpeg build is missing libx264";
    codec_ = avcodec_alloc_context3(encoder);
    frame_ = av_frame_alloc();
    packet_ = av_packet_alloc();
    if (!codec_ || !frame_ || !packet_) return "Cannot allocate video encoder buffers";
    codec_->width = options.width;
    codec_->height = options.height;
    codec_->framerate = av_d2q(options.fps, 100000);
    codec_->time_base = av_inv_q(codec_->framerate);
    codec_->pix_fmt = AV_PIX_FMT_YUV420P;
    codec_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    codec_->thread_count = 4;
    if (options.bitrateKbps) codec_->bit_rate = qMax<int64_t>(1, qRound64(*options.bitrateKbps * 1000));
    av_opt_set(codec_->priv_data, "preset", "veryfast", 0);
    av_opt_set(codec_->priv_data, "tune", "zerolatency", 0);
    int result = avcodec_open2(codec_, encoder, nullptr);
    if (result < 0) return ffmpegError("Open H.264 encoder", result);
    frame_->format = codec_->pix_fmt;
    frame_->width = codec_->width;
    frame_->height = codec_->height;
    result = av_frame_get_buffer(frame_, 32);
    if (result < 0) return ffmpegError("Allocate YUV frame", result);
    return muxer_.open(options.output, *codec_);
}

QString VideoWriter::write(const QImage& image) {
    if (image.isNull() || image.format() != QImage::Format_RGB32)
        return "Video source must supply a nonempty BGRA frame";
    scaler_ = sws_getCachedContext(scaler_, image.width(), image.height(), AV_PIX_FMT_BGRA,
        frame_->width, frame_->height, codec_->pix_fmt, SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!scaler_) return "Cannot initialize video color conversion";
    int result = av_frame_make_writable(frame_);
    if (result < 0) return ffmpegError("Make frame writable", result);
    const uint8_t* source[] = {image.constBits()};
    const int stride[] = {image.bytesPerLine()};
    result = sws_scale(scaler_, source, stride, 0, image.height(), frame_->data, frame_->linesize);
    if (result != frame_->height) return "Could not convert the complete video frame";
    frame_->pts = nextPts_++;
    frame_->duration = 1;
    return encode(frame_);
}

QString VideoWriter::encode(AVFrame* frame) {
    int result = avcodec_send_frame(codec_, frame);
    if (result < 0) return ffmpegError("Send frame to H.264 encoder", result);
    for (;;) {
        result = avcodec_receive_packet(codec_, packet_);
        if (result == AVERROR_EOF && !frame) return {};
        if (result == AVERROR(EAGAIN) && frame) return {};
        if (result < 0) return ffmpegError("Receive H.264 packet", result);
        if (packet_->duration <= 0) packet_->duration = 1;
        if (const QString error = muxer_.write(packet_, codec_->time_base); !error.isEmpty()) return error;
        ++framesWritten_;
    }
}

QString VideoWriter::finish() {
    const QString drain = encode(nullptr);
    const QString trailer = muxer_.finish();
    return drain.isEmpty() ? trailer : drain;
}
}
