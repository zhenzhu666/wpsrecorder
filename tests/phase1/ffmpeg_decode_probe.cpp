// Decode/seek/Qt-image handoff only. Transport UI, clock and audio output are later work.
#include <QtWidgets/QApplication>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <cstdio>
#include <stdexcept>
#include <string>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/error.h>
#include <libswscale/swscale.h>
}

static void require(int result, const char* operation) {
    if (result < 0) {
        char error[AV_ERROR_MAX_STRING_SIZE];
        av_strerror(result, error, sizeof(error));
        throw std::runtime_error(std::string(operation) + ": " + error);
    }
}

struct Resources {
    AVFormatContext* file = nullptr;
    AVCodecContext* video = nullptr;
    AVCodecContext* audio = nullptr;
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    ~Resources() {
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&video);
        avcodec_free_context(&audio);
        avformat_close_input(&file);
    }
};

static AVCodecContext* openDecoder(AVCodecParameters* parameters) {
    const AVCodec* codec = avcodec_find_decoder(parameters->codec_id);
    if (!codec) throw std::runtime_error("decoder unavailable");
    AVCodecContext* context = avcodec_alloc_context3(codec);
    if (!context) throw std::runtime_error("decoder allocation failed");
    try {
        require(avcodec_parameters_to_context(context, parameters), "codec parameters");
        require(avcodec_open2(context, codec, nullptr), "open decoder");
    } catch (...) { avcodec_free_context(&context); throw; }
    return context;
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (argc != 3 || QFile::exists(QString::fromLocal8Bit(argv[2]))) return 64;
    try {
        Resources r;
        if (!r.frame || !r.packet) throw std::runtime_error("frame/packet allocation failed");
        require(avformat_open_input(&r.file, argv[1], nullptr, nullptr), "open input");
        require(avformat_find_stream_info(r.file, nullptr), "stream info");
        const int videoIndex = av_find_best_stream(r.file, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        const int audioIndex = av_find_best_stream(r.file, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        require(videoIndex, "video stream");
        require(audioIndex, "audio stream");
        r.video = openDecoder(r.file->streams[videoIndex]->codecpar);
        r.audio = openDecoder(r.file->streams[audioIndex]->codecpar);
        int videoFrames = 0;
        qint64 audioSamples = 0;
        bool imageSaved = false;
        auto drain = [&](AVCodecContext* decoder, bool video) {
            int status;
            while ((status = avcodec_receive_frame(decoder, r.frame)) >= 0) {
                if (video) {
                    ++videoFrames;
                    if (!imageSaved) {
                        QImage image(r.frame->width, r.frame->height, QImage::Format_RGBA8888);
                        if (image.isNull()) throw std::runtime_error("Qt image allocation failed");
                        SwsContext* scaler = sws_getContext(r.frame->width, r.frame->height,
                            static_cast<AVPixelFormat>(r.frame->format), image.width(), image.height(),
                            AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr, nullptr, nullptr);
                        if (!scaler) throw std::runtime_error("scaler unavailable");
                        uint8_t* pixels[] = {image.bits(), nullptr, nullptr, nullptr};
                        int strides[] = {image.bytesPerLine(), 0, 0, 0};
                        const int rows = sws_scale(scaler, r.frame->data, r.frame->linesize,
                            0, r.frame->height, pixels, strides);
                        sws_freeContext(scaler);
                        if (rows != image.height()) throw std::runtime_error("incomplete image conversion");
                        QPainter painter(&image);
                        painter.setPen(QPen(Qt::red, 4));
                        painter.drawRect(2, 2, image.width() - 5, image.height() - 5);
                        painter.end();
                        if (!image.save(QString::fromLocal8Bit(argv[2]), "PNG")) throw std::runtime_error("Qt preview save failed");
                        imageSaved = true;
                    }
                } else audioSamples += r.frame->nb_samples;
                av_frame_unref(r.frame);
            }
            if (status != AVERROR(EAGAIN) && status != AVERROR_EOF) require(status, "receive frame");
        };
        int read;
        while ((read = av_read_frame(r.file, r.packet)) >= 0) {
            AVCodecContext* decoder = r.packet->stream_index == videoIndex ? r.video :
                r.packet->stream_index == audioIndex ? r.audio : nullptr;
            if (decoder) {
                require(avcodec_send_packet(decoder, r.packet), "send packet");
                drain(decoder, decoder == r.video);
            }
            av_packet_unref(r.packet);
        }
        if (read != AVERROR_EOF) require(read, "read input");
        require(avcodec_send_packet(r.video, nullptr), "flush video"); drain(r.video, true);
        require(avcodec_send_packet(r.audio, nullptr), "flush audio"); drain(r.audio, false);

        const AVRational timebase = r.file->streams[videoIndex]->time_base;
        const int64_t target = av_rescale_q(5 * AV_TIME_BASE, AV_TIME_BASE_Q, timebase);
        require(av_seek_frame(r.file, videoIndex, target, AVSEEK_FLAG_BACKWARD), "seek to five seconds");
        avcodec_flush_buffers(r.video);
        double seekSeconds = -1;
        while (seekSeconds < 0 && (read = av_read_frame(r.file, r.packet)) >= 0) {
            if (r.packet->stream_index == videoIndex) {
                require(avcodec_send_packet(r.video, r.packet), "send seek packet");
                int status;
                while ((status = avcodec_receive_frame(r.video, r.frame)) >= 0) {
                    if (r.frame->best_effort_timestamp != AV_NOPTS_VALUE) {
                        const double seconds = r.frame->best_effort_timestamp * av_q2d(timebase);
                        if (seconds >= 5.0 && seekSeconds < 0) seekSeconds = seconds;
                    }
                    av_frame_unref(r.frame);
                }
                if (status != AVERROR(EAGAIN) && status != AVERROR_EOF) require(status, "receive seek frame");
            }
            av_packet_unref(r.packet);
        }
        if (seekSeconds < 0) throw std::runtime_error("no frame after seek target");
        const QJsonObject info{{"video_frames", videoFrames}, {"audio_samples", audioSamples},
            {"seek_seconds", seekSeconds}, {"qt_image_saved", imageSaved},
            {"scope", "full decode, seek and Qt image composition; not a full player"}};
        std::puts(QJsonDocument(info).toJson(QJsonDocument::Compact).constData());
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
