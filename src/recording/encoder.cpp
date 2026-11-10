#include "encoder.h"
#include "audio_mixer.h"

extern "C" {
#include <libavutil/opt.h>
}

namespace wpsrecorder {
VideoWriter::~VideoWriter() {
    sws_freeContext(scaler_);
    av_packet_free(&packet_);
    av_frame_free(&frame_);
    avcodec_free_context(&codec_);
    av_frame_free(&audioFrame_);
    avcodec_free_context(&audioCodec_);
}

QString VideoWriter::open(const RecordingOptions& options) {
    if (const QString error = validateOptions(options); !error.isEmpty()) return error;
    if (options.container != "mp4") return "Recording currently supports MP4";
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
    if (options.audio != "none") {
        if (const auto error = openAudio(); !error.isEmpty()) return error;
    }
    return muxer_.open(options.output, *codec_, audioCodec_);
}

QString VideoWriter::openAudio() {
    const auto* encoder = avcodec_find_encoder(AV_CODEC_ID_AAC);
    if (!encoder) return "FFmpeg build is missing AAC";
    audioCodec_ = avcodec_alloc_context3(encoder);
    audioFrame_ = av_frame_alloc();
    if (!audioCodec_ || !audioFrame_) return "Cannot allocate AAC buffers";
    audioCodec_->sample_fmt = AV_SAMPLE_FMT_FLTP;
    audioCodec_->sample_rate = audioRate;
    audioCodec_->time_base = {1, audioRate};
    audioCodec_->ch_layout = AV_CHANNEL_LAYOUT_STEREO;
    audioCodec_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    audioCodec_->bit_rate = 128000;
    int result = avcodec_open2(audioCodec_, encoder, nullptr);
    if (result < 0) return ffmpegError("Open AAC encoder", result);
    audioFrame_->format = audioCodec_->sample_fmt;
    audioFrame_->sample_rate = audioRate;
    audioFrame_->nb_samples = audioCodec_->frame_size;
    result = av_channel_layout_copy(&audioFrame_->ch_layout, &audioCodec_->ch_layout);
    if (result < 0) return ffmpegError("Set AAC channel layout", result);
    result = av_frame_get_buffer(audioFrame_, 0);
    return result < 0 ? ffmpegError("Allocate AAC frame", result) : QString();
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
    return encode(codec_, frame_, false);
}

QString VideoWriter::writeAudio(const float* samples, int frames) {
    if (!audioFrame_ || frames <= 0 || frames > audioFrameSize()) return "Invalid AAC frame size";
    const int result = av_frame_make_writable(audioFrame_);
    if (result < 0) return ffmpegError("Make AAC frame writable", result);
    for (int channel = 0; channel < audioChannels; ++channel) {
        auto* plane = reinterpret_cast<float*>(audioFrame_->data[channel]);
        for (int i = 0; i < frames; ++i) plane[i] = samples[i * audioChannels + channel];
    }
    audioFrame_->nb_samples = frames;
    audioFrame_->pts = audioPts_;
    audioFrame_->duration = frames;
    audioPts_ += frames;
    return encode(audioCodec_, audioFrame_, true);
}

QString VideoWriter::encode(AVCodecContext* codec, AVFrame* frame, bool audio) {
    int result = avcodec_send_frame(codec, frame);
    if (result < 0) return ffmpegError(audio ? "Send samples to AAC encoder" : "Send frame to H.264 encoder", result);
    for (;;) {
        result = avcodec_receive_packet(codec, packet_);
        if (result == AVERROR_EOF && !frame) return {};
        if (result == AVERROR(EAGAIN) && frame) return {};
        if (result < 0) return ffmpegError(audio ? "Receive AAC packet" : "Receive H.264 packet", result);
        if (!audio && packet_->duration <= 0) packet_->duration = 1;
        if (const QString error = muxer_.write(packet_, codec->time_base, audio); !error.isEmpty()) return error;
        if (!audio) ++framesWritten_;
    }
}

QString VideoWriter::finish() {
    const QString video = encode(codec_, nullptr, false);
    const QString audio = audioCodec_ ? encode(audioCodec_, nullptr, true) : QString();
    const QString trailer = muxer_.finish();
    if (!video.isEmpty()) return video;
    return audio.isEmpty() ? trailer : audio;
}
}
