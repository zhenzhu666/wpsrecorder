#pragma once
#include <QtCore/QString>
#include <mutex>

namespace wpsrecorder {
enum class SessionState { Idle, Countdown, Starting, Recording, Paused, Stopping, Error };
struct SessionSnapshot {
    SessionState state = SessionState::Idle;
    QString lastError;
    bool recordingStarted = false;
};
class RecordingSession {
public:
    bool requestStart(int countdownSeconds);
    bool countdownElapsed();
    bool markRecording();
    bool pause();
    bool resume();
    bool requestStop();
    bool completeCleanup();
    bool fail(const QString& reason);
    SessionSnapshot snapshot() const;
private:
    mutable std::mutex mutex_;
    SessionSnapshot current_;
};
}
