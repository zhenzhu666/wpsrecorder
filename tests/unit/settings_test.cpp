#include "file_sandbox.h"
#include "recording/screenshot.h"
#include "support/settings.h"
#include <QtGui/QImage>

using namespace wpsrecorder;

TEST_F(FileSandbox, SettingsRoundTripAndMissingFileDefaults) {
    const auto ini = path("settings.ini");
    EXPECT_EQ(loadSettings(ini).fps, 30);
    RecorderSettings input;
    input.outputDirectory = directory.path();
    input.resolution = QSize(1280, 720);
    input.fps = 24;
    input.audio = "system";
    input.countdown = 5;
    ASSERT_TRUE(saveSettings(ini, input).isEmpty());
    const auto actual = loadSettings(ini);
    EXPECT_EQ(actual.outputDirectory, input.outputDirectory);
    EXPECT_EQ(actual.resolution, input.resolution);
    EXPECT_EQ(actual.fps, input.fps);
    EXPECT_EQ(actual.audio, input.audio);
    EXPECT_EQ(actual.countdown, input.countdown);
}

TEST_F(FileSandbox, ScreenshotPreservesPixelsAndDoesNotOverwrite) {
    QImage frame(8, 4, QImage::Format_RGB32);
    frame.fill(Qt::green);
    frame.setPixelColor(5, 2, Qt::white);
    const auto output = path("shot.png");
    ASSERT_TRUE(saveScreenshot(frame, output).isEmpty());
    EXPECT_EQ(QImage(output).pixelColor(5, 2), QColor(Qt::white));
    const auto before = read(output);
    frame.fill(Qt::red);
    EXPECT_FALSE(saveScreenshot(frame, output).isEmpty());
    EXPECT_EQ(read(output), before);
}
