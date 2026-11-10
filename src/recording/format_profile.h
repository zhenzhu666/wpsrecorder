#pragma once
#include <QtCore/QString>
extern "C" {
#include <libavcodec/codec_id.h>
}

namespace wpsrecorder {
struct FormatProfile {
    const char* muxer;
    AVCodecID video;
    AVCodecID audio;
};
const FormatProfile* formatProfile(const QString& extension);
}
