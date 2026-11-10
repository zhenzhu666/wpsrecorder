#include "recording/session.h"
#include <gtest/gtest.h>

using wpsrecorder::RecordingSession;

TEST(Timeline, CountdownAndPauseDoNotAdvanceMediaTime) {
    constexpr qint64 second = 1000000000;
    for (const int countdown : {0, 3, 5}) {
        RecordingSession session;
        const qint64 start = (20 + countdown) * second;
        ASSERT_TRUE(session.requestStart(countdown));
        EXPECT_EQ(session.snapshot(start).durationNs, 0);
        if (countdown) ASSERT_TRUE(session.countdownElapsed());
        ASSERT_TRUE(session.markRecording(start));
        ASSERT_TRUE(session.pause(start + 5 * second));
        EXPECT_EQ(session.snapshot(start + 7 * second).durationNs, 5 * second);
        ASSERT_TRUE(session.resume(start + 8 * second));
        ASSERT_TRUE(session.requestStop(start + 13 * second));
        EXPECT_EQ(session.snapshot(start + 18 * second).durationNs, 10 * second);
    }
}