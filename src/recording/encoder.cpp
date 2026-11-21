#include "encoder.h"
#include "audio_mixer.h"
#include "format_profile.h"
#include "support/output_file.h"
#include <QtCore/QFileInfo>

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

QString VideoWriter::open(const RecordingOptions& options, qint64 testWriteLimit) {
    const auto* profile = formatProfile(options.container);
    if (!profile) return "Unknown output format";
    if (profile->video == AV_CODEC_ID_NONE) {
        if (options.audio == "none") return "WAV export requires audio";
        if (QFileInfo(options.output).suffix().compare("wav", Qt::CaseInsensitive) != 0)
            return "Output extension must be .wav";
        if (const auto error = validateOutputPath(options.output); !error.isEmpty()) return error;
    } else {
        if (const auto error = validateOptions(options); !error.isEmpty()) return error;
        if (const auto error = openVideo(options, profile->video); !error.isEmpty()) return error;
    }
    packet_ = av_packet_alloc();
    if (!packet_) return "Cannot allocate encoder packet";
    if (options.audio != "none") {
        if (const auto error = openAudio(profile->audio); !error.isEmpty()) return error;
    }
    return muxer_.open(options.output, profile->muxer, codec_, audioCodec_, testWriteLimit);
}

QString VideoWriter::openVideo(const RecordingOptions& options, AVCodecID id) {
    if (options.fps < 1 || options.fps > 240 || options.bitrateKbps.value_or(0) > maxVideoBitrateKbps)
        return "Frame rate or bitrate is outside the encoder range";
    const AVCodec* encoder = id == AV_CODEC_ID_H264 ? avcodec_find_encoder_by_name("libx264")
                                                   : avcodec_find_encoder(id);
    if (!encoder) return "FFmpeg build is missing the requested video encoder";
    codec_ = avcodec_alloc_context3(encoder);
    frame_ = av_frame_alloc();
    if (!codec_ || !frame_) return "Cannot allocate video encoder buffers";
    codec_->width = options.width;
    codec_->height = options.height;
    codec_->framerate = av_d2q(options.fps, id == AV_CODEC_ID_MPEG4 ? 65535 : 100000);
    codec_->time_base = av_inv_q(codec_->framerate);
    codec_->pix_fmt = AV_PIX_FMT_YUV420P;
    codec_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    codec_->thread_count = 4;
    if (options.bitrateKbps) codec_->bit_rate = qMax<int64_t>(1, qRound64(*options.bitrateKbps * 1000));
    if (id == AV_CODEC_ID_H264) {
        av_opt_set(codec_->priv_data, "preset", "veryfast", 0);
        av_opt_set(codec_->priv_data, "tune", "zerolatency", 0);
    } else if (!options.bitrateKbps) {
        codec_->bit_rate = 2000000;
    }
    int result = avcodec_open2(codec_, encoder, nullptr);
    if (result < 0) return ffmpegError("Open video encoder", result);
    frame_->format = codec_->pix_fmt;
    frame_->width = codec_->width;
    frame_->height = codec_->height;
    result = av_frame_get_buffer(frame_, 32);
    if (result < 0) return ffmpegError("Allocate YUV frame", result);
    return {};
}

QString VideoWriter::openAudio(AVCodecID id) {
    const auto* encoder = avcodec_find_encoder(id);
    if (!encoder) return "FFmpeg build is missing the requested audio encoder";
    audioCodec_ = avcodec_alloc_context3(encoder);
    audioFrame_ = av_frame_alloc();
    if (!audioCodec_ || !audioFrame_) return "Cannot allocate audio buffers";
    audioCodec_->sample_fmt = id == AV_CODEC_ID_AAC ? AV_SAMPLE_FMT_FLTP : AV_SAMPLE_FMT_S16;
    audioCodec_->sample_rate = audioRate;
    audioCodec_->time_base = {1, audioRate};
    audioCodec_->ch_layout = AV_CHANNEL_LAYOUT_STEREO;
    audioCodec_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    audioCodec_->bit_rate = 128000;
    int result = avcodec_open2(audioCodec_, encoder, nullptr);
    if (result < 0) return ffmpegError("Open audio encoder", result);
    audioFrame_->format = audioCodec_->sample_fmt;
    audioFrame_->sample_rate = audioRate;
    audioBlockSize_ = audioCodec_->frame_size ? audioCodec_->frame_size : 1024;
    audioFrame_->nb_samples = audioBlockSize_;
    result = av_channel_layout_copy(&audioFrame_->ch_layout, &audioCodec_->ch_layout);
    if (result < 0) return ffmpegError("Set audio channel layout", result);
    result = av_frame_get_buffer(audioFrame_, 0);
    return result < 0 ? ffmpegError("Allocate audio frame", result) : QString();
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
    if (!audioFrame_ || frames <= 0 || frames > audioFrameSize()) return "Invalid audio frame size";
    audioFrame_->nb_samples = audioBlockSize_;
    const int result = av_frame_make_writable(audioFrame_);
    if (result < 0) return ffmpegError("Make audio frame writable", result);
    if (audioCodec_->sample_fmt == AV_SAMPLE_FMT_FLTP) {
        for (int channel = 0; channel < audioChannels; ++channel) {
            auto* plane = reinterpret_cast<float*>(audioFrame_->data[channel]);
            for (int i = 0; i < frames; ++i) plane[i] = samples[i * audioChannels + channel];
        }
    } else {
        auto* packed = reinterpret_cast<qint16*>(audioFrame_->data[0]);
        for (int i = 0; i < frames * audioChannels; ++i)
            packed[i] = qBound(-32768, qRound(samples[i] * 32768), 32767);
    }
    audioFrame_->nb_samples = frames;
    audioFrame_->pts = audioPts_;
    audioFrame_->duration = frames;
    audioPts_ += frames;
    return encode(audioCodec_, audioFrame_, true);
}

QString VideoWriter::encode(AVCodecContext* codec, AVFrame* frame, bool audio) {
    int result = avcodec_send_frame(codec, frame);
    if (result < 0) return ffmpegError(audio ? "Send samples to audio encoder" : "Send frame to video encoder", result);
    for (;;) {
        result = avcodec_receive_packet(codec, packet_);
        if (result == AVERROR_EOF && !frame) return {};
        if (result == AVERROR(EAGAIN) && frame) return {};
        if (result < 0) return ffmpegError(audio ? "Receive audio packet" : "Receive video packet", result);
        if (!audio && packet_->duration <= 0) packet_->duration = 1;
        if (const QString error = muxer_.write(packet_, codec->time_base, audio); !error.isEmpty()) return error;
        if (!audio) ++framesWritten_;
    }
}

QString VideoWriter::finish(bool publish) {
    const QString video = codec_ ? encode(codec_, nullptr, false) : QString();
    const QString audio = audioCodec_ ? encode(audioCodec_, nullptr, true) : QString();
    const QString trailer = muxer_.finish(publish && video.isEmpty() && audio.isEmpty());
    if (!video.isEmpty()) return video;
    return audio.isEmpty() ? trailer : audio;
}
}
