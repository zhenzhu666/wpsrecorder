#include "session.h"
#include <chrono>

namespace wpsrecorder {
qint64 monotonicNanos() {
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}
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
bool RecordingSession::markRecording(qint64 now) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Starting) return false;
    current_.state = SessionState::Recording;
    current_.recordingStarted = true;
    activeSinceNs_ = now;
    return true;
}
bool RecordingSession::pause(qint64 now) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Recording) return false;
    current_.durationNs += qMax(qint64(0), now - activeSinceNs_);
    current_.state = SessionState::Paused;
    return true;
}
bool RecordingSession::resume(qint64 now) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state != SessionState::Paused) return false;
    activeSinceNs_ = now;
    current_.state = SessionState::Recording;
    return true;
}
bool RecordingSession::requestStop(qint64 now) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_.state == SessionState::Idle || current_.state == SessionState::Stopping || current_.state == SessionState::Error) return false;
    if (current_.state == SessionState::Recording)
        current_.durationNs += qMax(qint64(0), now - activeSinceNs_);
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
    if (current_.state == SessionState::Recording)
        current_.durationNs += qMax(qint64(0), monotonicNanos() - activeSinceNs_);
    current_.state = SessionState::Error;
    current_.lastError = reason;
    return true;
}
SessionSnapshot RecordingSession::snapshot(qint64 now) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto result = current_;
    if (result.state == SessionState::Recording)
        result.durationNs += qMax(qint64(0), now - activeSinceNs_);
    return result;
}
}
