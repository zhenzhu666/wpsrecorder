#include "control_channel.h"
#include "recording/encoder.h"
#include "recording/compositor.h"
#include "recording/screenshot.h"
#include "recording/audio_capture.h"
#include "recording/audio_mixer.h"
#include "recording/session.h"
#include "recording/video_capture.h"
#include "support/output_file.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QDeadlineTimer>
#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonDocument>
#include <QtCore/QProcess>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <QtCore/QTimer>
#include <QtCore/QUuid>
#include <QtNetwork/QLocalServer>
#include <QtNetwork/QLocalSocket>
#include <windows.h>
#include <psapi.h>
#include <sddl.h>
#include <cmath>

namespace wpsrecorder {
namespace {
constexpr int startupTimeout = 15000;
constexpr int commandTimeout = 10000;
constexpr int messageLimit = 4096;

QJsonObject failure(const QString& error) { return {{"error", error}}; }

QString channelName() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return {};
    DWORD size = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &size);
    QByteArray info(size, '\0');
    const bool ok = GetTokenInformation(token, TokenUser, info.data(), size, &size);
    CloseHandle(token);
    DWORD session = 0;
    wchar_t* sid = nullptr;
    if (!ok || !ProcessIdToSessionId(GetCurrentProcessId(), &session) ||
        !ConvertSidToStringSidW(reinterpret_cast<const TOKEN_USER*>(info.constData())->User.Sid, &sid))
        return {};
    const QString name = QString("%1-%2-%3").arg(QCoreApplication::applicationName()).arg(session)
        .arg(QString::fromWCharArray(sid));
    LocalFree(sid);
    return name;
}

std::wstring mutexName(const QString& channel) { return ("Local\\" + channel).toStdWString(); }

struct Instance {
    HANDLE handle = nullptr;
    ~Instance() { release(); }
    void release() {
        if (handle) CloseHandle(handle);
        handle = nullptr;
    }
};

bool isCurrentSessionClient(const QLocalSocket& socket) {
    DWORD current = 0;
    ULONG peer = 0;
    return ProcessIdToSessionId(GetCurrentProcessId(), &current) &&
           GetNamedPipeClientSessionId(reinterpret_cast<HANDLE>(socket.socketDescriptor()), &peer) && peer == current;
}

bool send(QLocalSocket& socket, const QByteArray& message) {
    if (socket.write(message + '\n') != message.size() + 1) return false;
    QDeadlineTimer deadline(2000);
    while (socket.bytesToWrite() > 0 && !deadline.hasExpired())
        if (!socket.waitForBytesWritten(int(deadline.remainingTime()))) return false;
    return socket.bytesToWrite() == 0;
}

QJsonObject receive(QLocalSocket& socket, int timeout) {
    socket.setReadBufferSize(messageLimit);
    QDeadlineTimer deadline(timeout);
    while (!socket.canReadLine() && socket.bytesAvailable() < messageLimit && !deadline.hasExpired())
        if (!socket.waitForReadyRead(int(deadline.remainingTime()))) break;
    if (!socket.canReadLine()) return failure("Recording worker did not send a complete reply");
    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(socket.readLine(messageLimit), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return failure("Invalid recording worker reply");
    return document.object();
}

quint64 cpuTime() {
    FILETIME created{}, exited{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return 0;
    const auto ticks = [](FILETIME time) { return (quint64(time.dwHighDateTime) << 32) | time.dwLowDateTime; };
    return ticks(kernel) + ticks(user);
}

QJsonObject status(const char* state, double seconds = 0, qint64 frames = 0, double memory = 0, double cpu = 0) {
    return {{"state", state}, {"duration_sec", seconds}, {"frames_written", frames},
            {"avg_fps", seconds > 0 ? frames / seconds : 0.0}, {"mem_mb", memory}, {"cpu_pct", cpu}};
}
}

namespace {
QString readFirstFrame(VideoCapture& capture, const RecordingOptions& options, QImage& frame, bool picker,
                       const std::function<QString()>& afterConsent = {}) {
    if (const auto error = capture.openTarget(options, picker, afterConsent); !error.isEmpty()) return error;
    QDeadlineTimer deadline(4500);
    while (!deadline.hasExpired()) {
        if (const auto error = capture.poll(frame); !error.isEmpty()) return error;
        if (!frame.isNull()) return {};
        QThread::msleep(10);
    }
    return "Timed out waiting for the first WGC frame";
}

QImage syntheticFrame(const RecordingOptions& options, QRgb fill) {
    QImage image(options.target == "region" ? QSize(64, 48) : QSize(32, 24), QImage::Format_RGB32);
    image.fill(fill);
    if (options.target == "region") {
        for (int y = 0; y < image.height(); ++y)
            for (int x = image.width() / 2; x < image.width(); ++x)
                image.setPixel(x, y, qRgb(25, 205, 45));
    }
    return image;
}
}

QString captureScreenshot(const RecordingOptions& options, bool synthetic, bool picker) {
    QImage image;
    if (synthetic) image = syntheticFrame(options, qRgb(210, 35, 30));
    else {
        VideoCapture capture(picker);
        if (const auto error = readFirstFrame(capture, options, image, picker); !error.isEmpty()) return error;
    }
    return saveScreenshot(composeFrame(image, options.region), options.output);
}

QJsonObject launchWorker(const QStringList& arguments, const QString& executable,
                         const std::function<void(int)>& progress, const std::atomic_bool* cancel) {
    const QString name = QCoreApplication::applicationName() + "-startup-" + QUuid::createUuid().toString(QUuid::Id128);
    QLocalServer startup;
    startup.setSocketOptions(QLocalServer::UserAccessOption);
    if (!startup.listen(name)) return failure(startup.errorString());
    QProcess child;
    child.setProgram(executable.isEmpty() ? QCoreApplication::applicationFilePath() : executable);
    child.setArguments(arguments + QStringList{"--worker-channel", name});
    child.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* process) {
        // Inherited pipe handles would keep the calling terminal's streams open after --start exits.
        process->inheritHandles = false;
        process->startupInfo->dwFlags &= ~STARTF_USESTDHANDLES;
    });
    if (!child.startDetached()) return failure("Cannot start recording worker: " + child.errorString());
    QDeadlineTimer deadline(arguments.contains("--pick-display") || arguments.contains("--pick-target") ? 105000 : startupTimeout);
    if (!startup.hasPendingConnections() && !startup.waitForNewConnection(int(deadline.remainingTime())))
        return failure("Timed out waiting for the recording worker");
    const std::unique_ptr<QLocalSocket> peer(startup.nextPendingConnection());
    if (!peer || !isCurrentSessionClient(*peer))
        return failure("Recording worker did not connect from this Windows session");
    peer->setReadBufferSize(messageLimit);
    bool cancelSent = false;
    while (!deadline.hasExpired()) {
        if (cancel && *cancel && !cancelSent) {
            cancelSent = true;
            if (!send(*peer, "cancel")) return failure("Could not cancel recording startup");
        }
        if (peer->canReadLine()) {
            const auto reply = receive(*peer, 0);
            if (reply.contains("error")) {
                if (peer->state() == QLocalSocket::ConnectedState) peer->waitForDisconnected(1000);
                return reply;
            }
            if (reply["ready"].toBool()) return reply;
            if (!reply["countdown"].isDouble()) break;
            if (progress) progress(reply["countdown"].toInt());
        } else {
            if (peer->state() != QLocalSocket::ConnectedState || peer->bytesAvailable() >= messageLimit) break;
            peer->waitForReadyRead(qMin(50, int(deadline.remainingTime())));
        }
    }
    return failure("Recording worker did not confirm startup");
}

QJsonObject requestWorker(const QByteArray& command) {
    const QString name = channelName();
    if (name.isEmpty()) return failure("Cannot identify the current Windows user and session");
    QLocalSocket socket;
    socket.connectToServer(name);
    if (!socket.waitForConnected(1500)) {
        const HANDLE active = OpenMutexW(SYNCHRONIZE, FALSE, mutexName(name).c_str());
        const DWORD result = GetLastError();
        if (active) CloseHandle(active);
        if (active || result != ERROR_FILE_NOT_FOUND || socket.error() != QLocalSocket::ServerNotFoundError)
            return failure("Cannot connect to recording worker: " + socket.errorString());
        return (command == "status" || command == "view") ? status("idle") : failure("No recording session is active");
    }
    if (!send(socket, command)) return failure("Cannot send command to recording worker");
    const auto reply = receive(socket, commandTimeout);
    if (reply.contains("error") || reply["ok"].toBool() || (command == "stop" && reply["stopped"].toBool()) ||
        ((command == "status" || command == "view") && reply["state"] == "recording")) return reply;
    return failure("Unexpected recording worker reply");
}

int runWorker(const RecordingOptions& options, const QString& startupChannel, bool synthetic, bool pickDisplay) {
    QLocalSocket startup;
    if (!startupChannel.isEmpty()) {
        startup.connectToServer(startupChannel);
        if (!startup.waitForConnected(2000)) return 1;
    }
    const auto failStartup = [&](const QString& error) {
        if (startup.isOpen()) send(startup, QJsonDocument(failure(error)).toJson(QJsonDocument::Compact));
        else QTextStream(stderr) << error << Qt::endl;
        return 1;
    };
    const QString name = channelName();
    if (name.isEmpty()) return failStartup("Cannot identify the current Windows user and session");
    Instance instance;
    instance.handle = CreateMutexW(nullptr, FALSE, mutexName(name).c_str());
    const DWORD mutexResult = GetLastError();
    if (!instance.handle) return failStartup("Cannot reserve the recording session");
    if (mutexResult == ERROR_ALREADY_EXISTS) return failStartup("A recording session is already active");

    if (const QString error = validateOptions(options); !error.isEmpty()) return failStartup(error);
    RecordingSession session;
    session.requestStart(options.countdownSeconds);

    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    server.setMaxPendingConnections(8);
    if (!server.listen(name)) return failStartup(server.errorString());

    const auto cancelled = [&] {
        return !startupChannel.isEmpty() &&
            (startup.state() != QLocalSocket::ConnectedState || startup.bytesAvailable() > 0);
    };
    const auto beforeCapture = [&]() -> QString {
        for (int remaining = options.countdownSeconds; remaining > 0; --remaining) {
            if (cancelled()) return "Recording startup canceled";
            if (startup.isOpen() && !send(startup, QJsonDocument(QJsonObject{{"countdown", remaining}})
                                                   .toJson(QJsonDocument::Compact)))
                return "Recording startup canceled";
            if (startupChannel.isEmpty()) QThread::msleep(1000);
            else startup.waitForReadyRead(1000);
        }
        if (cancelled()) return "Recording startup canceled";
        if (options.countdownSeconds) session.countdownElapsed();
        if (startup.isOpen() && !send(startup, "{\"countdown\":0}")) return "Recording startup canceled";
        return {};
    };

    QImage frame;
    std::unique_ptr<VideoCapture> capture;
    if (synthetic) {
        const auto consent = qgetenv("WPSRECORDER_TEST_CONSENT");
        if (pickDisplay && !consent.isEmpty()) {
            QThread::msleep(100);
            if (consent == "cancel") return failStartup("Display selection canceled");
            if (consent == "timeout") return failStartup("Display selection timed out");
            if (consent == "wrong-target")
                return failStartup(validatePrimaryPickerSelection(QSize(800, 600), QSize(1920, 1080), 1, true));
        }
        if (const auto error = beforeCapture(); !error.isEmpty()) return failStartup(error);
        frame = syntheticFrame(options, qRgb(230, 40, 30));
    } else {
        if (!pickDisplay) {
            if (const auto error = beforeCapture(); !error.isEmpty()) return failStartup(error);
        }
        capture = std::make_unique<VideoCapture>(pickDisplay);
        if (const auto error = readFirstFrame(*capture, options, frame, pickDisplay, beforeCapture); !error.isEmpty())
            return failStartup(error);
    }
    const std::array<bool, 2> sources{
        options.audio == "mic" || options.audio == "mix",
        options.audio == "system" || options.audio == "mix"
    };
    const bool hasAudio = sources[0] || sources[1];
    const QByteArray testAudio = synthetic ? qgetenv("WPSRECORDER_TEST_AUDIO") : QByteArray();
    if (hasAudio && testAudio == "device-busy") return failStartup("Audio device busy (test input)");
    std::array<std::unique_ptr<AudioCapture>, 2> inputs;
    if (!synthetic) {
        for (int i = 0; i < int(inputs.size()); ++i) {
            if (!sources[i]) continue;
            inputs[i] = std::make_unique<AudioCapture>();
            if (const auto error = inputs[i]->open(i == 1); !error.isEmpty()) return failStartup(error);
            if (const auto error = inputs[i]->start(); !error.isEmpty()) return failStartup(error);
        }
    } else if (hasAudio) {
        frame.fill(Qt::white);
    }

    const QSize canvas(options.width, options.height);
    const auto videoFrame = [&] { return composeFrame(frame, options.region, canvas); };
    auto firstFrame = videoFrame();
    if (firstFrame.isNull()) return failStartup("Capture region lies outside the source");
    VideoWriter writer;
    if (cancelled()) return failStartup("Recording startup canceled");
    bool injected = false;
    const auto limit = synthetic ? qEnvironmentVariableIntValue("WPSRECORDER_TEST_DISK_LIMIT", &injected) : 0;
    if (const auto error = writer.open(options, injected ? limit : -1); !error.isEmpty()) return failStartup(error);
    if (const auto error = writer.write(firstFrame); !error.isEmpty()) {
        writer.finish(false);
        return failStartup(error + "; inspect the partial file: " + partialOutputPath(options.output));
    }
    firstFrame = {};
    qint64 spanStartNs = monotonicNanos();
    qint64 spanMediaNs = 0;
    session.markRecording(spanStartNs);
    AudioMixer mixer;
    constexpr qint64 levelHoldNs = 500000000;
    struct InputLevel { float peak = 0; qint64 updatedNs = 0; };
    std::array<InputLevel, 2> levels{};
    const auto observeLevel = [&](int source, const float* samples, int frames) {
        float peak = 0;
        for (int channelSample = 0; channelSample < frames * audioChannels; ++channelSample)
            peak = qMax(peak, std::abs(samples[channelSample]));
        const auto now = monotonicNanos();
        auto& level = levels[source];
        if (peak >= level.peak || now - level.updatedNs >= levelHoldNs)
            level = {qMin(peak, 1.0f), now};
    };
    const auto sampleAt = [](qint64 ns) { return qRound64(ns * (audioRate / 1e9)); };
    const auto collectAudio = [&](qint64 now) -> QString {
        const auto end = sampleAt(spanMediaNs + now - spanStartNs);
        const auto spanStart = sampleAt(spanMediaNs);
        for (int i = 0; i < int(inputs.size()); ++i) {
            if (!inputs[i]) continue;
            const auto error = inputs[i]->drain([&](qint64 timestamp, const float* samples, int count) {
                const auto first = sampleAt(spanMediaNs + timestamp - spanStartNs);
                const auto begin = qMax(first, spanStart);
                const auto limit = qMin(first + count, end);
                if (limit > begin) {
                    const auto* active = samples + (begin - first) * audioChannels;
                    const int frames = int(limit - begin);
                    observeLevel(i, active, frames);
                    mixer.push(i, begin, active, frames);
                }
            });
            if (!error.isEmpty()) return error;
        }
        return {};
    };
    const auto writeAudio = [&](bool final) -> QString {
        if (!hasAudio) return {};
        const auto target = qRound64(writer.framesWritten() * audioRate / options.fps)
            - (final ? 0 : audioRate / 8);
        while (target > mixer.position()) {
            const auto left = target - mixer.position();
            const int block = writer.audioFrameSize();
            if (!final && left < block) break;
            const int frames = int(qMin<qint64>(left, block));
            if (synthetic && testAudio != "silent") {
                std::vector<float> tone(size_t(frames) * audioChannels);
                for (int source = 0; source < int(sources.size()); ++source) {
                    if (!sources[source]) continue;
                    if ((source == 0 && testAudio == "system-only") ||
                        (source == 1 && testAudio == "mic-only")) continue;
                    const double step = (source == 0 ? 440.0 : 660.0) * 6.283185307179586 / audioRate;
                    for (int i = 0; i < frames; ++i) {
                        const auto sample = mixer.position() + i;
                        const float gain = sample % audioRate < audioRate * 0.14 ? 0.16f : 0.055f;
                        tone[i * 2] = tone[i * 2 + 1] = gain * float(std::sin(sample * step));
                    }
                    mixer.push(source, mixer.position(), tone.data(), frames);
                    observeLevel(source, tone.data(), frames);
                }
            }
            const auto samples = mixer.take(frames);
            if (const auto error = writer.writeAudio(samples.data(), frames); !error.isEmpty()) return error;
        }
        return {};
    };

    QElapsedTimer wallClock;
    wallClock.start();
    const quint64 cpuStart = cpuTime();
    const int cores = qMax(1, QThread::idealThreadCount());
    QTimer timer;
    timer.setTimerType(Qt::PreciseTimer);
    timer.setSingleShot(true);
    QTimer audioTimer;
    QTimer targetTimer;
    audioTimer.setInterval(20);
    const bool hasDevices = inputs[0] || inputs[1];
    qint64 submitted = 1;

    const auto finish = [&](QString error) {
        timer.stop();
        audioTimer.stop();
        targetTimer.stop();
        const auto now = monotonicNanos();
        if (error.isEmpty() && session.snapshot(now).state == SessionState::Recording)
            error = collectAudio(now);
        session.requestStop(now);
        const auto audioError = writeAudio(true);
        if (error.isEmpty()) error = audioError;
        const QString trailer = writer.finish(error.isEmpty());
        if (error.isEmpty()) error = trailer;
        for (auto& input : inputs) input.reset();
        capture.reset();
        if (error.isEmpty()) session.completeCleanup();
        else {
            error += "; inspect the partial file: " + partialOutputPath(options.output);
            session.fail(error);
            QTextStream(stderr) << error << Qt::endl;
        }
        server.close();
        instance.release();
        QCoreApplication::exit(error.isEmpty() ? 0 : 1);
        return error.isEmpty() ? QJsonObject{{"stopped", true}, {"output", options.output}} : failure(error);
    };

    const auto pauseRecording = [&]() -> QJsonObject {
        const auto now = monotonicNanos();
        QString error = collectAudio(now);
        session.pause(now);
        levels = {};
        audioTimer.stop();
        timer.stop();
        for (auto& input : inputs)
            if (input && error.isEmpty()) error = input->pause();
        return error.isEmpty() ? QJsonObject{{"ok", true}} : finish(error);
    };
    if (capture && options.target == "window") {
        QObject::connect(&targetTimer, &QTimer::timeout, &server, [&] {
            if (capture->targetClosed()) finish({});
            else if (capture->targetMinimized() && session.snapshot().state == SessionState::Recording)
                pauseRecording();
        });
        targetTimer.start(80);
    }

    const auto schedule = [&] {
        const double activeMs = session.snapshot().durationNs / 1e6;
        double until = 1000.0 * submitted / options.fps - activeMs;
        if (options.durationSeconds)
            until = qMin(until, *options.durationSeconds * 1000.0 - activeMs);
        timer.start(qBound(1, int(qBound(0.0, std::ceil(until), 1000.0)), 1000));
    };
    QObject::connect(&audioTimer, &QTimer::timeout, &server, [&] {
        if (const auto error = collectAudio(monotonicNanos()); !error.isEmpty()) finish(error);
    });
    if (hasDevices) audioTimer.start();
    QObject::connect(&timer, &QTimer::timeout, &server, [&] {
        if (options.durationSeconds && session.snapshot().durationNs / 1e9 >= *options.durationSeconds) {
            finish({});
            return;
        }
        if (options.durationSeconds && submitted / options.fps >= *options.durationSeconds) {
            schedule();
            return;
        }
        if (capture) {
            if (options.target == "window" && capture->targetMinimized()) {
                pauseRecording();
                return;
            }
            QImage next;
            if (const auto error = capture->poll(next); !error.isEmpty()) {
                finish(options.target == "window" && capture->targetClosed() ? QString() : error);
                return;
            }
            if (!next.isNull()) frame = std::move(next);
        } else if (options.target == "region") {
            frame = syntheticFrame(options, qRgb(210, 35, 30));
        } else if (hasAudio && std::fmod(submitted / options.fps, 1.0) < 0.14) {
            frame.fill(Qt::white);
        } else {
            frame.fill(submitted / 5 % 2 ? qRgb(30, 210, 50) : qRgb(230, 40, 30));
        }
        if (hasAudio && testAudio == "device-lost" && submitted >= options.fps / 2) {
            finish("Audio device lost");
            return;
        }
        if (const auto error = writer.write(videoFrame()); !error.isEmpty()) {
            finish(error);
            return;
        }
        if (const auto error = writeAudio(false); !error.isEmpty()) {
            finish(error);
            return;
        }
        ++submitted;
        schedule();
    });

    const bool stallStatus = synthetic && qEnvironmentVariableIsSet("WPSRECORDER_TEST_STALL_STATUS");
    QObject::connect(&server, &QLocalServer::newConnection, &server, [&] {
        while (auto* peer = server.nextPendingConnection()) {
            if (!isCurrentSessionClient(*peer)) {
                peer->abort();
                peer->deleteLater();
                continue;
            }
            peer->setReadBufferSize(messageLimit);
            QObject::connect(peer, &QLocalSocket::disconnected, peer, &QObject::deleteLater);
            QTimer::singleShot(stallStatus ? 12000 : 2000, peer, &QLocalSocket::abort);
            const auto handle = [&, peer] {
                if (!peer->canReadLine()) return;
                const auto command = peer->readLine();
                if (stallStatus && command == "status\n") return;
                QJsonObject reply;
                if (command == "stop\n" && session.snapshot().recordingStarted) {
                    reply = finish({});
                } else if (command == "pause\n" && session.snapshot().state == SessionState::Recording) {
                    reply = pauseRecording();
                } else if (command == "resume\n" && session.snapshot().state == SessionState::Paused) {
                    QString error;
                    if (capture && capture->targetMinimized()) {
                        send(*peer, QJsonDocument(failure("Restore the capture window before resuming")).toJson(QJsonDocument::Compact));
                        peer->disconnectFromServer();
                        return;
                    }
                    for (auto& input : inputs)
                        if (input && error.isEmpty()) error = input->start();
                    if (error.isEmpty()) {
                        spanMediaNs = session.snapshot().durationNs;
                        spanStartNs = monotonicNanos();
                        session.resume(spanStartNs);
                        if (hasDevices) audioTimer.start();
                        schedule();
                        reply = {{"ok", true}};
                    } else {
                        reply = finish(error);
                    }
                } else if (command.startsWith("shot ") && session.snapshot().recordingStarted) {
                    const auto path = QString::fromUtf8(QByteArray::fromBase64(command.mid(5).trimmed()));
                    const auto error = saveScreenshot(composeFrame(frame, options.region), path);
                    reply = error.isEmpty() ? QJsonObject{{"ok", true}} : failure(error);
                } else if ((command == "status\n" || command == "view\n") && session.snapshot().recordingStarted) {
                    PROCESS_MEMORY_COUNTERS memory{};
                    GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory));
                    const double seconds = session.snapshot().durationNs / 1e9;
                    const quint64 now = cpuTime();
                    const double wallSeconds = wallClock.nsecsElapsed() / 1e9;
                    const double percent = wallSeconds > 0 && now >= cpuStart
                        ? (now - cpuStart) / (1e5 * wallSeconds * cores) : 0;
                    reply = status("recording", seconds, writer.framesWritten(),
                                   memory.WorkingSetSize / 1048576.0, qBound(0.0, percent, 100.0));
                    if (command == "view\n") {
                        const bool paused = session.snapshot().state == SessionState::Paused;
                        reply["paused"] = paused;
                        reply["output"] = options.output;
                        reply["targetMinimized"] = capture && capture->targetMinimized();
                        if (capture) reply["capture_backend"] = capture->usesDesktopDuplication() ? "dxgi" : "wgc";
                        QJsonObject audioLevels;
                        const auto now = monotonicNanos();
                        for (int source = 0; source < int(sources.size()); ++source) {
                            const auto& level = levels[source];
                            audioLevels[source == 0 ? "mic" : "system"] = !sources[source] ? QJsonValue()
                                : QJsonValue(!paused && now - level.updatedNs < levelHoldNs ? double(level.peak) : 0.0);
                        }
                        reply["audio_levels"] = audioLevels;
                    }
                } else {
                    reply = failure("Invalid command or no active recording");
                }
                send(*peer, QJsonDocument(reply).toJson(QJsonDocument::Compact));
                peer->disconnectFromServer();
            };
            QObject::connect(peer, &QLocalSocket::readyRead, peer, handle);
            handle();
        }
    });
    if (startup.isOpen()) {
        if (!send(startup, R"({"ready":true})")) {
            writer.finish(false);
            return 1;
        }
        startup.disconnectFromServer();
    }
    schedule();
    return QCoreApplication::exec();
}

}
