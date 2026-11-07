#include "session.h"
namespace wpsrecorder {
bool RecordingSession::requestStart(int seconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Idle || (seconds != 0 && seconds != 3 && seconds != 5)) return false;
    current_ = {};
    current_.state = seconds ? SessionState::Countdown : SessionState::Starting;
    return true;
}
bool RecordingSession::countdownElapsed() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Countdown) return false;
    current_.state = SessionState::Starting;
    return true;
}
bool RecordingSession::markRecording() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Starting) return false;
    current_.state = SessionState::Recording;
    current_.recordingStarted = true;
    return true;
}
bool RecordingSession::pause() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Recording) return false;
    current_.state = SessionState::Paused;
    return true;
}
bool RecordingSession::resume() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Paused) return false;
    current_.state = SessionState::Recording;
    return true;
}
bool RecordingSession::requestStop() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state == SessionState::Idle || current_.state == SessionState::Stopping || current_.state == SessionState::Error) return false;
    current_.state = SessionState::Stopping;
    return true;
}
bool RecordingSession::completeCleanup() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Stopping && current_.state != SessionState::Error) return false;
    current_.state = SessionState::Idle;
    current_.recordingStarted = false;
    return true;
}
bool RecordingSession::fail(const QString& reason) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state == SessionState::Idle || current_.state == SessionState::Error || reason.trimmed().isEmpty()) return false;
    current_.state = SessionState::Error;
    current_.lastError = reason;
    return true;
}
SessionSnapshot RecordingSession::snapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_;
}
}
