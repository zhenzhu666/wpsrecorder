#include <gtest/gtest.h>
#include "recording/session.h"
#include <atomic>
#include <thread>
#include <vector>
using namespace wpsrecorder;

TEST(SessionTest, CompletesLegalLifecycleAndRequiresCleanupBeforeRestart) {
    RecordingSession session;
    EXPECT_EQ(session.snapshot().state, SessionState::Idle);
    ASSERT_TRUE(session.requestStart(3));
    EXPECT_EQ(session.snapshot().state, SessionState::Countdown);
    ASSERT_TRUE(session.countdownElapsed());
    EXPECT_EQ(session.snapshot().state, SessionState::Starting);
    ASSERT_TRUE(session.markRecording());
    ASSERT_TRUE(session.pause()); EXPECT_EQ(session.snapshot().state, SessionState::Paused);
    ASSERT_TRUE(session.resume()); EXPECT_EQ(session.snapshot().state, SessionState::Recording);
    ASSERT_TRUE(session.requestStop()); EXPECT_EQ(session.snapshot().state, SessionState::Stopping);
    EXPECT_FALSE(session.requestStart(0));
    ASSERT_TRUE(session.completeCleanup()); EXPECT_EQ(session.snapshot().state, SessionState::Idle);
    EXPECT_TRUE(session.requestStart(0));
}

TEST(SessionTest, RejectsOutOfOrderCommandsWithoutChangingState) {
    RecordingSession session;
    EXPECT_FALSE(session.countdownElapsed()); EXPECT_FALSE(session.markRecording());
    EXPECT_FALSE(session.pause()); EXPECT_FALSE(session.resume()); EXPECT_FALSE(session.requestStop());
    EXPECT_FALSE(session.completeCleanup()); EXPECT_FALSE(session.fail("idle error"));
    EXPECT_FALSE(session.requestStart(4)); EXPECT_EQ(session.snapshot().state, SessionState::Idle);
    ASSERT_TRUE(session.requestStart(0));
    EXPECT_FALSE(session.requestStart(0)); EXPECT_FALSE(session.pause()); EXPECT_FALSE(session.resume());
    EXPECT_FALSE(session.countdownElapsed()); EXPECT_FALSE(session.completeCleanup());
    EXPECT_EQ(session.snapshot().state, SessionState::Starting);
    ASSERT_TRUE(session.markRecording());
    EXPECT_FALSE(session.markRecording()); EXPECT_FALSE(session.resume());
    ASSERT_TRUE(session.pause()); EXPECT_FALSE(session.pause());
    ASSERT_TRUE(session.requestStop()); EXPECT_FALSE(session.requestStop()); EXPECT_FALSE(session.resume());
}

TEST(SessionTest, CancelDuringCountdownStillWaitsForCleanup) {
    RecordingSession session;
    ASSERT_TRUE(session.requestStart(5)); ASSERT_TRUE(session.requestStop());
    EXPECT_EQ(session.snapshot().state, SessionState::Stopping);
    EXPECT_FALSE(session.snapshot().recordingStarted);
    EXPECT_FALSE(session.requestStart(0));
    ASSERT_TRUE(session.completeCleanup()); EXPECT_EQ(session.snapshot().state, SessionState::Idle);
}

TEST(SessionTest, FailurePreservesReasonUntilNextAcceptedStart) {
    RecordingSession session;
    ASSERT_TRUE(session.requestStart(0));
    EXPECT_FALSE(session.fail("   ")); EXPECT_EQ(session.snapshot().state, SessionState::Starting);
    ASSERT_TRUE(session.fail("synthetic device failure"));
    EXPECT_EQ(session.snapshot().state, SessionState::Error);
    EXPECT_EQ(session.snapshot().lastError, QString("synthetic device failure"));
    EXPECT_FALSE(session.requestStart(0)); EXPECT_FALSE(session.fail("second error"));
    ASSERT_TRUE(session.completeCleanup());
    EXPECT_EQ(session.snapshot().lastError, QString("synthetic device failure"));
    ASSERT_TRUE(session.requestStart(0)); EXPECT_TRUE(session.snapshot().lastError.isEmpty());
}

TEST(SessionTest, MarksRecordingOnlyAfterStartAndKeepsItThroughStopping) {
    RecordingSession session;
    ASSERT_TRUE(session.requestStart(0)); EXPECT_FALSE(session.snapshot().recordingStarted);
    ASSERT_TRUE(session.markRecording()); EXPECT_TRUE(session.snapshot().recordingStarted);
    ASSERT_TRUE(session.requestStop()); EXPECT_TRUE(session.snapshot().recordingStarted);
    ASSERT_TRUE(session.completeCleanup()); EXPECT_FALSE(session.snapshot().recordingStarted);
}

TEST(SessionTest, ConcurrentStartsHaveExactlyOneWinner) {
    RecordingSession session;
    std::atomic<int> ready{0}, winners{0}; std::atomic<bool> go{false};
    std::vector<std::thread> threads;
    for (int i = 0; i < 32; ++i) threads.emplace_back([&] {
        ++ready; while (!go.load()) std::this_thread::yield();
        if (session.requestStart(0)) ++winners;
    });
    while (ready.load() != 32) std::this_thread::yield(); go = true;
    for (auto& thread : threads) thread.join();
    EXPECT_EQ(winners.load(), 1); EXPECT_EQ(session.snapshot().state, SessionState::Starting);
}
