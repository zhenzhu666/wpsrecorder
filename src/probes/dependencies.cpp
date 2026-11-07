// Phase 1 ABI probe only: no recording or product CLI behavior is implemented.
#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <cstdio>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QJsonArray muxers;
    for (const char* name : {"mp4", "mov", "avi", "flv", "wav"}) {
        if (!av_guess_format(name, nullptr, nullptr)) return 2;
        muxers.append(name);
    }
    const QJsonObject info{
        {"qt", qVersion()}, {"ffmpeg", av_version_info()},
        {"avcodec_runtime", static_cast<int>(avcodec_version())},
        {"avcodec_headers", LIBAVCODEC_VERSION_INT},
        {"h264_encoder", avcodec_find_encoder_by_name("libx264") != nullptr},
        {"aac_encoder", avcodec_find_encoder(AV_CODEC_ID_AAC) != nullptr},
        {"muxers", muxers}
    };
    const auto json = QJsonDocument(info).toJson(QJsonDocument::Compact);
    std::puts(json.constData());
    return 0;
}
