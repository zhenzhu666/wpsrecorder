#include "media_reader.h"
#include "recording/audio_mixer.h"
#include "recording/muxer.h"
#include <QtCore/QFileInfo>
#include <algorithm>
#include <cmath>
extern "C" {
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace wpsrecorder {
struct MediaReader::Impl {
    AVFormatContext* format = nullptr;
    AVCodecContext* codec = nullptr;
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    SwsContext* scale = nullptr;
    SwrContext* resample = nullptr;
    AVStream* stream = nullptr;
    int index = -1;
    bool audio = false;
    bool draining = false;
    double origin = 0;
    double fallbackTime = 0;
    int inputRate = 0;
    int inputFormat = AV_SAMPLE_FMT_NONE;
    AVChannelLayout inputLayout{};

    ~Impl() {
        sws_freeContext(scale);
        swr_free(&resample);
        av_channel_layout_uninit(&inputLayout);
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&codec);
        avformat_close_input(&format);
    }

    QString convert(DecodedMediaFrame& output) {
        const auto stamp = frame->best_effort_timestamp;
        output.time = stamp == AV_NOPTS_VALUE ? fallbackTime : stamp * av_q2d(stream->time_base) - origin;
        if (!audio) {
            const auto fps = av_guess_frame_rate(format, stream, frame);
            fallbackTime = output.time + (fps.num > 0 ? av_q2d(av_inv_q(fps)) : 1.0 / 30);
            output.image = QImage(frame->width, frame->height, QImage::Format_RGB32);
            if (output.image.isNull()) return "Cannot allocate decoded image";
            scale = sws_getCachedContext(scale, frame->width, frame->height,
                static_cast<AVPixelFormat>(frame->format), frame->width, frame->height,
                AV_PIX_FMT_BGRA, SWS_BILINEAR, nullptr, nullptr, nullptr);
            if (!scale) return "Cannot initialize image conversion";
            uint8_t* target[] = {output.image.bits()};
            const int stride[] = {output.image.bytesPerLine()};
            if (sws_scale(scale, frame->data, frame->linesize, 0, frame->height, target, stride) != frame->height)
                return "Cannot convert decoded image";
            return {};
        }
        if (frame->sample_rate <= 0 || !av_channel_layout_check(&frame->ch_layout))
            return "Invalid decoded audio format";
        if (!resample || inputRate != frame->sample_rate || inputFormat != frame->format ||
            av_channel_layout_compare(&inputLayout, &frame->ch_layout)) {
            swr_free(&resample);
            av_channel_layout_uninit(&inputLayout);
            int result = av_channel_layout_copy(&inputLayout, &frame->ch_layout);
            if (result < 0) return ffmpegError("Copy decoded audio layout", result);
            inputRate = frame->sample_rate;
            inputFormat = frame->format;
            const AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
            result = swr_alloc_set_opts2(&resample, &stereo, AV_SAMPLE_FMT_FLT, audioRate, &inputLayout,
                static_cast<AVSampleFormat>(inputFormat), inputRate, 0, nullptr);
            if (result >= 0) result = swr_init(resample);
            if (result < 0) return ffmpegError("Initialize decoded audio resampler", result);
        }
        fallbackTime = output.time + double(frame->nb_samples) / inputRate;
        return convertAudio(output, const_cast<const uint8_t**>(frame->extended_data), frame->nb_samples);
    }

    QString convertAudio(DecodedMediaFrame& output, const uint8_t** input, int frames) {
        if (!resample) return {};
        output.time -= double(swr_get_delay(resample, audioRate)) / audioRate;
        const int capacity = swr_get_out_samples(resample, frames);
        if (capacity < 0) return ffmpegError("Size resampled audio", capacity);
        output.audio.resize(size_t(capacity) * audioChannels);
        auto* target = reinterpret_cast<uint8_t*>(output.audio.data());
        const int count = swr_convert(resample, &target, capacity, input, frames);
        if (count < 0) return ffmpegError("Resample decoded audio", count);
        output.audio.resize(size_t(count) * audioChannels);
        return {};
    }
};

MediaReader::MediaReader() = default;
MediaReader::~MediaReader() = default;

QString MediaReader::open(const QString& path, bool audio, bool required) {
    impl_ = std::make_unique<Impl>();
    auto& state = *impl_;
    if (!QFileInfo(path).isFile()) return "Choose an existing local media file";
    if (!state.packet || !state.frame) return "Cannot allocate media decoder buffers";
    state.audio = audio;
    AVDictionary* options = nullptr;
    av_dict_set(&options, "protocol_whitelist", "file", 0);
    const auto name = QFileInfo(path).absoluteFilePath().toUtf8();
    int result = avformat_open_input(&state.format, name.constData(), nullptr, &options);
    av_dict_free(&options);
    if (result < 0) return ffmpegError("Open input media", result);
    result = avformat_find_stream_info(state.format, nullptr);
    if (result < 0) return ffmpegError("Inspect input streams", result);
    const AVCodec* decoder = nullptr;
    state.index = av_find_best_stream(state.format, audio ? AVMEDIA_TYPE_AUDIO : AVMEDIA_TYPE_VIDEO,
                                     -1, -1, &decoder, 0);
    if (state.index == AVERROR_STREAM_NOT_FOUND && !required) return {};
    if (state.index < 0) return ffmpegError(audio ? "Find audio stream" : "Find video stream", state.index);
    state.stream = state.format->streams[state.index];
    state.codec = avcodec_alloc_context3(decoder);
    if (!state.codec) return "Cannot allocate media decoder";
    result = avcodec_parameters_to_context(state.codec, state.stream->codecpar);
    if (result >= 0) {
        state.codec->pkt_timebase = state.stream->time_base;
        state.codec->thread_count = 2;
        result = avcodec_open2(state.codec, decoder, nullptr);
    }
    if (result < 0) return ffmpegError("Open media decoder", result);
    if (state.format->start_time != AV_NOPTS_VALUE)
        state.origin = state.format->start_time / double(AV_TIME_BASE);
    return {};
}

bool MediaReader::available() const { return impl_ && impl_->codec; }
QSize MediaReader::size() const { return {impl_->codec->width, impl_->codec->height}; }
double MediaReader::duration() const {
    const auto& state = *impl_;
    if (state.stream->duration != AV_NOPTS_VALUE)
        return state.stream->duration * av_q2d(state.stream->time_base);
    return state.format->duration == AV_NOPTS_VALUE ? 0 : state.format->duration / double(AV_TIME_BASE);
}
double MediaReader::fps() const {
    const auto& state = *impl_;
    const auto fps = av_guess_frame_rate(state.format, state.stream, nullptr);
    return fps.num > 0 ? av_q2d(fps) : 30;
}

QString MediaReader::seek(double time) {
    if (!available()) return {};
    auto& state = *impl_;
    const double tick = av_q2d(state.stream->time_base);
    const auto target = qRound64((time + state.origin) / tick);
    const int result = av_seek_frame(state.format, state.index, target, AVSEEK_FLAG_BACKWARD);
    if (result < 0) return ffmpegError("Seek input media", result);
    avcodec_flush_buffers(state.codec);
    swr_free(&state.resample);
    state.draining = false;
    state.fallbackTime = time;
    return {};
}

QString MediaReader::next(DecodedMediaFrame& frame) {
    frame = {};
    if (!available()) return {};
    auto& state = *impl_;
    for (;;) {
        int result = avcodec_receive_frame(state.codec, state.frame);
        if (result == AVERROR_EOF) {
            frame.time = state.fallbackTime;
            return state.convertAudio(frame, nullptr, 0);
        }
        if (result >= 0) {
            const auto error = state.convert(frame);
            av_frame_unref(state.frame);
            if (!error.isEmpty() || !state.audio || !frame.audio.empty()) return error;
            continue;
        }
        if (result != AVERROR(EAGAIN) || state.draining) return ffmpegError("Decode media frame", result);
        do {
            av_packet_unref(state.packet);
            result = av_read_frame(state.format, state.packet);
        } while (result >= 0 && state.packet->stream_index != state.index);
        if (result == AVERROR_EOF) state.draining = true;
        else if (result < 0) return ffmpegError("Read media packet", result);
        result = avcodec_send_packet(state.codec, state.draining ? nullptr : state.packet);
        av_packet_unref(state.packet);
        if (result < 0) return ffmpegError("Submit media packet", result);
    }
}

QString VideoTrack::seek(double time) {
    current_ = {};
    next_ = {};
    ended_ = false;
    return reader.seek(time);
}

QString VideoTrack::frameAt(double time, QImage& image) {
    while (!ended_) {
        if (!next_.image.isNull()) {
            if (next_.time > time + 0.000001) break;
            current_ = std::move(next_.image);
        }
        if (const auto error = reader.next(next_); !error.isEmpty()) return error;
        ended_ = next_.image.isNull();
    }
    image = current_.isNull() ? next_.image : current_;
    return image.isNull() ? QString("No decodable video frame") : QString();
}

QString AudioTrack::seek(double time) {
    next_ = {};
    first_ = previousEnd_ = 0;
    ended_ = false;
    return reader.seek(time);
}

QString AudioTrack::read(qint64 start, int count, float* output) {
    std::fill_n(output, count * audioChannels, 0.0f);
    const qint64 end = start + count;
    while (!ended_) {
        const auto frames = qint64(next_.audio.size() / audioChannels);
        if (frames && first_ + frames > start) {
            if (first_ >= end) break;
            const auto from = qMax(start, first_);
            const auto to = qMin(end, first_ + frames);
            std::copy_n(next_.audio.data() + (from - first_) * audioChannels, (to - from) * audioChannels,
                        output + (from - start) * audioChannels);
            if (first_ + frames >= end) break;
        }
        previousEnd_ = first_ + frames;
        if (const auto error = reader.next(next_); !error.isEmpty()) return error;
        ended_ = next_.audio.empty();
        first_ = qRound64(next_.time * audioRate);
        if (frames && std::abs(first_ - previousEnd_) <= audioRate / 500) first_ = previousEnd_;
    }
    return {};
}
}
