#include <gtest/gtest.h>
#include <QtCore/QLibraryInfo>
#include <QtCore/QVersionNumber>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavfilter/avfilter.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
}

TEST(DependencyBoundary, HeadersMatchLoadedDlls) {
    EXPECT_EQ(avcodec_version(), LIBAVCODEC_VERSION_INT);
    EXPECT_EQ(avformat_version(), LIBAVFORMAT_VERSION_INT);
    EXPECT_EQ(avfilter_version(), LIBAVFILTER_VERSION_INT);
    EXPECT_EQ(swscale_version(), LIBSWSCALE_VERSION_INT);
    EXPECT_EQ(swresample_version(), LIBSWRESAMPLE_VERSION_INT);
    EXPECT_STREQ(qVersion(), QT_VERSION_STR);
}

TEST(DependencyBoundary, RequiredEncodersAndMuxersArePresent) {
    EXPECT_NE(avcodec_find_encoder_by_name("libx264"), nullptr);
    EXPECT_NE(avcodec_find_encoder(AV_CODEC_ID_AAC), nullptr);
    EXPECT_NE(avcodec_find_encoder(AV_CODEC_ID_MPEG4), nullptr);
    EXPECT_NE(avcodec_find_encoder(AV_CODEC_ID_PCM_S16LE), nullptr);
    for (const char* name : {"mp4", "mov", "avi", "flv", "wav"}) {
        EXPECT_NE(av_guess_format(name, nullptr, nullptr), nullptr) << name;
    }
    EXPECT_NE(avfilter_get_by_name("amix"), nullptr);
}
