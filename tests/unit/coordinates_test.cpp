#include "recording/compositor.h"
#include "recording/video_capture.h"
#include <QtGui/QPainter>
#include <gtest/gtest.h>

using namespace wpsrecorder;

TEST(CaptureCoordinates, PrimaryPickerRejectsWindowsEvenAtPrimarySize) {
    const QSize primary(1920, 1080);
    EXPECT_TRUE(validatePrimaryPickerSelection(primary, primary, 1, false).isEmpty());
    const auto window = validatePrimaryPickerSelection(primary, primary, 1, true);
    EXPECT_TRUE(window.contains("Capture range to Window"));
    EXPECT_FALSE(validatePrimaryPickerSelection(QSize(1280, 720), primary, 1, false).isEmpty());
    EXPECT_FALSE(validatePrimaryPickerSelection(primary, primary, 2, false).isEmpty());
}

TEST(CaptureCoordinates, RegionUsesMonitorLocalPhysicalPixels) {
    EXPECT_EQ(physicalRegion(QRect(10, 20, 40, 30), QSize(160, 120), QSize(240, 180)),
              QRect(15, 30, 60, 45));
    EXPECT_EQ(physicalRegion(QRect(1, 1, 2, 2), QSize(8, 8), QSize(10, 10)),
              QRect(1, 1, 3, 3));
}

TEST(CaptureCoordinates, CropKeepsCursorRelativeToRegionAndWindowFitsCanvas) {
    QImage source(8, 4, QImage::Format_RGB32);
    source.fill(Qt::red);
    source.setPixelColor(5, 2, Qt::white);
    const auto crop = composeFrame(source, QRect(4, 1, 3, 3));
    ASSERT_EQ(crop.size(), QSize(3, 3));
    EXPECT_EQ(crop.pixelColor(1, 1), QColor(Qt::white));
    EXPECT_TRUE(composeFrame(source, QRect(6, 0, 4, 2)).isNull());
    const auto fitted = composeFrame(source, {}, QSize(8, 8));
    EXPECT_EQ(fitted.size(), QSize(8, 8));
    EXPECT_EQ(fitted.pixelColor(5, 4), QColor(Qt::white));
    EXPECT_EQ(fitted.pixelColor(0, 0), QColor(Qt::black));
}

TEST(CaptureCoordinates, PortraitAndSquareSourcesKeepTheirShapeOnWideCanvas) {
    QImage portrait(4, 8, QImage::Format_RGB32);
    portrait.fill(Qt::green);
    const auto fitted = composeFrame(portrait, {}, QSize(16, 8));
    EXPECT_EQ(fitted.pixelColor(5, 4), QColor(Qt::black));
    EXPECT_EQ(fitted.pixelColor(6, 4), QColor(Qt::green));
    EXPECT_EQ(fitted.pixelColor(9, 4), QColor(Qt::green));
    EXPECT_EQ(fitted.pixelColor(10, 4), QColor(Qt::black));
    EXPECT_EQ(composeFrame(portrait, {}, portrait.size()), portrait);

    portrait.fill(Qt::red);
    for (int y = 2; y < 6; ++y)
        for (int x = 0; x < 4; ++x) portrait.setPixelColor(x, y, Qt::green);
    const auto cropped = composeFrame(portrait, QRect(0, 2, 4, 4), QSize(16, 8));
    EXPECT_EQ(cropped.pixelColor(3, 4), QColor(Qt::black));
    EXPECT_EQ(cropped.pixelColor(4, 0), QColor(Qt::green));
    EXPECT_EQ(cropped.pixelColor(11, 7), QColor(Qt::green));
    EXPECT_EQ(cropped.pixelColor(12, 4), QColor(Qt::black));
}

TEST(CaptureCoordinates, CircleKeepsItsShapeOnWideCanvas) {
    QImage source(64, 64, QImage::Format_RGB32);
    source.fill(Qt::black);
    {
        QPainter painter(&source);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::white);
        painter.drawEllipse(QRect(16, 16, 32, 32));
    }
    const auto fitted = composeFrame(source, source.rect(), QSize(128, 64));
    ASSERT_EQ(fitted.size(), QSize(128, 64));
    EXPECT_EQ(fitted.pixelColor(50, 32), QColor(Qt::white));
    EXPECT_EQ(fitted.pixelColor(64, 18), QColor(Qt::white));
    EXPECT_EQ(fitted.pixelColor(44, 32), QColor(Qt::black));
    EXPECT_EQ(fitted.pixelColor(64, 12), QColor(Qt::black));
}
