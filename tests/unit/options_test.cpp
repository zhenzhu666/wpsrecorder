#include "file_sandbox.h"
#include "recording/options.h"
#include <QtCore/QFileInfo>
#include <limits>
using namespace wpsrecorder;

class OptionsTest : public FileSandbox {
protected:
    RecordingOptions valid() const { RecordingOptions options; options.output = path(); return options; }
};

TEST_F(OptionsTest, AcceptsDefaultsWithoutCreatingAFile) {
    auto options = valid();
    EXPECT_TRUE(validateOptions(options).isEmpty());
    EXPECT_FALSE(QFileInfo::exists(options.output));
}

TEST_F(OptionsTest, RejectsNonPositiveOddAndUnsafeDimensions) {
    for (const auto size : {QSize(0, 1080), QSize(-2, 1080), QSize(1920, 0),
            QSize(1919, 1080), QSize(1920, 1079), QSize(1073741824, 2)}) {
        auto options = valid(); options.width = size.width(); options.height = size.height();
        EXPECT_FALSE(validateOptions(options).isEmpty()) << size.width() << 'x' << size.height();
    }
}

TEST_F(OptionsTest, RejectsNonFiniteOrNonPositiveRatesAndDuration) {
    for (double value : {0.0, -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        auto options = valid(); options.fps = value;
        EXPECT_FALSE(validateOptions(options).isEmpty());
        options = valid(); options.bitrateKbps = value;
        EXPECT_FALSE(validateOptions(options).isEmpty());
        options = valid(); options.durationSeconds = value;
        EXPECT_FALSE(validateOptions(options).isEmpty());
    }
    auto options = valid(); options.fps = 29.97; options.bitrateKbps = 2500; options.durationSeconds = 0.5;
    EXPECT_TRUE(validateOptions(options).isEmpty());
}

TEST_F(OptionsTest, AcceptsFourVideoContainersAndRejectsAudioOnlyRecordingOrConflicts) {
    for (const QString format : {"mp4", "mov", "avi", "flv"}) {
        auto options = valid(); options.container = format; options.output = path("movie." + format.toUpper());
        EXPECT_TRUE(validateOptions(options).isEmpty());
    }
    auto options = valid(); options.container = "wav"; options.output = path("sound.wav");
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options = valid(); options.container = "avi";
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options = valid(); options.container = "unknown";
    EXPECT_FALSE(validateOptions(options).isEmpty());
}

TEST_F(OptionsTest, RejectsInvalidSourcesAndMissingTargetMetadata) {
    for (const QString source : {"none", "mic", "system", "mix"}) {
        auto options = valid(); options.audio = source;
        EXPECT_TRUE(validateOptions(options).isEmpty());
    }
    auto options = valid(); options.audio = "microphone";
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options = valid(); options.target = "unknown";
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options = valid(); options.displayIndex = -1;
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options = valid(); options.target = "window";
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options.windowId = 1;
    EXPECT_TRUE(validateOptions(options).isEmpty()); // Metadata only; do not access a real HWND.
    options = valid(); options.target = "region";
    EXPECT_FALSE(validateOptions(options).isEmpty());
    options.region = QRect(-100, 0, 640, 360);
    EXPECT_TRUE(validateOptions(options).isEmpty());
}

TEST_F(OptionsTest, AcceptsOnlySpecifiedCountdownChoices) {
    for (int seconds : {0, 3, 5}) { auto options = valid(); options.countdownSeconds = seconds; EXPECT_TRUE(validateOptions(options).isEmpty()); }
    for (int seconds : {-1, 1, 4, 10}) { auto options = valid(); options.countdownSeconds = seconds; EXPECT_FALSE(validateOptions(options).isEmpty()); }
}

TEST_F(OptionsTest, RejectsInvalidPathsAndExistingOutput) {
    for (const QString output : {QString(), QString("relative.mp4"), path("missing/file.mp4"),
            path("name:stream.mp4"), path("NUL.mp4"), path("trailing.mp4 "), path("bad?.mp4")}) {
        auto options = valid(); options.output = output;
        EXPECT_FALSE(validateOptions(options).isEmpty()) << output.toStdString();
    }
    QFile existing(path()); ASSERT_TRUE(existing.open(QIODevice::WriteOnly | QIODevice::NewOnly)); existing.write("original"); existing.close();
    EXPECT_FALSE(validateOptions(valid()).isEmpty());
    EXPECT_EQ(read(path()), QByteArray("original"));
}
