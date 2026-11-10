#pragma once
#include <QtCore/QString>
#include <mutex>

namespace wpsrecorder {
qint64 monotonicNanos();
enum class SessionState { Idle, Countdown, Starting, Recording, Paused, Stopping, Error };
struct SessionSnapshot {
    SessionState state = SessionState::Idle;
    QString lastError;
    bool recordingStarted = false;
    qint64 durationNs = 0;
};
class RecordingSession {
public:
    bool requestStart(int countdownSeconds);
    bool countdownElapsed();
    bool markRecording(qint64 now = monotonicNanos());
    bool pause(qint64 now = monotonicNanos());
    bool resume(qint64 now = monotonicNanos());
    bool requestStop(qint64 now = monotonicNanos());
    bool completeCleanup();
    bool fail(const QString& reason);
    SessionSnapshot snapshot(qint64 now = monotonicNanos()) const;
private:
    mutable std::mutex mutex_;
    SessionSnapshot current_;
    qint64 activeSinceNs_ = 0;
};
}
