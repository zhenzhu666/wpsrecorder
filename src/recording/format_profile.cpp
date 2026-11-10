#include "format_profile.h"

namespace wpsrecorder {
const FormatProfile* formatProfile(const QString& extension) {
    static const FormatProfile formats[] = {
        {"mp4", AV_CODEC_ID_H264, AV_CODEC_ID_AAC},
        {"mov", AV_CODEC_ID_H264, AV_CODEC_ID_AAC},
        {"avi", AV_CODEC_ID_MPEG4, AV_CODEC_ID_PCM_S16LE},
        {"flv", AV_CODEC_ID_H264, AV_CODEC_ID_AAC},
        {"wav", AV_CODEC_ID_NONE, AV_CODEC_ID_PCM_S16LE},
    };
    for (const auto& format : formats)
        if (extension == QLatin1String(format.muxer)) return &format;
    return nullptr;
}
}
