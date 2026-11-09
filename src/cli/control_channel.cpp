#include "control_channel.h"
#include "recording/encoder.h"
#include "recording/session.h"
#include "recording/video_capture.h"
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

QJsonObject launchWorker(const QStringList& arguments) {
    const QString name = QCoreApplication::applicationName() + "-startup-" + QUuid::createUuid().toString(QUuid::Id128);
    QLocalServer startup;
    startup.setSocketOptions(QLocalServer::UserAccessOption);
    if (!startup.listen(name)) return failure(startup.errorString());
    QProcess child;
    child.setProgram(QCoreApplication::applicationFilePath());
    child.setArguments(arguments + QStringList{"--worker-channel", name});
    child.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* process) {
        // Inherited pipe handles would keep the calling terminal's streams open after --start exits.
        process->inheritHandles = false;
        process->startupInfo->dwFlags &= ~STARTF_USESTDHANDLES;
    });
    if (!child.startDetached()) return failure("Cannot start recording worker: " + child.errorString());
    QDeadlineTimer deadline(startupTimeout);
    if (!startup.hasPendingConnections() && !startup.waitForNewConnection(int(deadline.remainingTime())))
        return failure("Timed out waiting for the recording worker");
    const std::unique_ptr<QLocalSocket> peer(startup.nextPendingConnection());
    if (!peer || !isCurrentSessionClient(*peer))
        return failure("Recording worker did not connect from this Windows session");
    const QJsonObject reply = receive(*peer, int(deadline.remainingTime()));
    if (reply.contains("error") || reply["ready"].toBool()) return reply;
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
        return command == "status" ? status("idle") : failure("No recording session is active");
    }
    if (!send(socket, command)) return failure("Cannot send command to recording worker");
    const auto reply = receive(socket, commandTimeout);
    if (reply.contains("error") || (command == "stop" && reply["stopped"].toBool()) ||
        (command == "status" && reply["state"] == "recording")) return reply;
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
    if (options.container != "mp4" || options.audio != "none") return failStartup("Phase 3 supports video-only MP4");
    RecordingSession session;
    session.requestStart(options.countdownSeconds);

    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    server.setMaxPendingConnections(8);
    if (!server.listen(name)) return failStartup(server.errorString());

    QImage frame;
    std::unique_ptr<VideoCapture> capture;
    if (synthetic) {
        frame = QImage(32, 32, QImage::Format_RGB32);
        frame.fill(qRgb(230, 40, 30));
    } else {
        capture = std::make_unique<VideoCapture>(pickDisplay);
        const auto error = pickDisplay ? capture->openDisplayWithPicker() : capture->openDisplay();
        if (!error.isEmpty()) return failStartup(error);
        QDeadlineTimer firstFrame(4500);
        while (frame.isNull() && !firstFrame.hasExpired()) {
            if (const auto error = capture->poll(frame); !error.isEmpty()) return failStartup(error);
            if (frame.isNull()) QThread::msleep(10);
        }
        if (frame.isNull()) return failStartup("Timed out waiting for the first WGC frame");
    }
    VideoWriter writer;
    if (const auto error = writer.open(options); !error.isEmpty()) return failStartup(error);
    if (const auto error = writer.write(frame); !error.isEmpty()) return failStartup(error + "; output may be incomplete");
    session.markRecording();

    QElapsedTimer elapsed;
    elapsed.start();
    const quint64 cpuStart = cpuTime();
    const int cores = qMax(1, QThread::idealThreadCount());
    QTimer timer;
    timer.setTimerType(Qt::PreciseTimer);
    timer.setSingleShot(true);
    qint64 submitted = 1;

    const auto finish = [&](QString error) {
        timer.stop();
        session.requestStop();
        const QString trailer = writer.finish();
        if (error.isEmpty()) error = trailer;
        capture.reset();
        if (error.isEmpty()) session.completeCleanup();
        else {
            error += "; output may be incomplete";
            session.fail(error);
            QTextStream(stderr) << error << Qt::endl;
        }
        server.close();
        instance.release();
        QCoreApplication::exit(error.isEmpty() ? 0 : 1);
        return error.isEmpty() ? QJsonObject{{"stopped", true}} : failure(error);
    };

    const auto schedule = [&] {
        double until = 1000.0 * submitted / options.fps - elapsed.nsecsElapsed() / 1e6;
        if (options.durationSeconds)
            until = qMin(until, *options.durationSeconds * 1000.0 - elapsed.nsecsElapsed() / 1e6);
        timer.start(qBound(1, int(qBound(0.0, std::ceil(until), 1000.0)), 1000));
    };
    QObject::connect(&timer, &QTimer::timeout, &server, [&] {
        if (options.durationSeconds && elapsed.nsecsElapsed() / 1e9 >= *options.durationSeconds) {
            finish({});
            return;
        }
        if (capture) {
            QImage next;
            if (const auto error = capture->poll(next); !error.isEmpty()) {
                finish(error);
                return;
            }
            if (!next.isNull()) frame = std::move(next);
        } else {
            frame.fill(submitted / 5 % 2 ? qRgb(30, 210, 50) : qRgb(230, 40, 30));
        }
        if (const auto error = writer.write(frame); !error.isEmpty()) {
            finish(error);
            return;
        }
        ++submitted;
        schedule();
    });

    QObject::connect(&server, &QLocalServer::newConnection, &server, [&] {
        while (auto* peer = server.nextPendingConnection()) {
            if (!isCurrentSessionClient(*peer)) {
                peer->abort();
                peer->deleteLater();
                continue;
            }
            peer->setReadBufferSize(64);
            QObject::connect(peer, &QLocalSocket::disconnected, peer, &QObject::deleteLater);
            QTimer::singleShot(2000, peer, &QLocalSocket::abort);
            const auto handle = [&, peer] {
                if (!peer->canReadLine()) return;
                const auto command = peer->readLine();
                QJsonObject reply;
                if (command == "stop\n" && session.snapshot().recordingStarted) {
                    reply = finish({});
                } else if (command == "status\n" && session.snapshot().recordingStarted) {
                    PROCESS_MEMORY_COUNTERS memory{};
                    GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory));
                    const double seconds = elapsed.nsecsElapsed() / 1e9;
                    const quint64 now = cpuTime();
                    const double percent = seconds > 0 && now >= cpuStart
                        ? (now - cpuStart) / (1e5 * seconds * cores) : 0;
                    reply = status("recording", seconds, writer.framesWritten(),
                                   memory.WorkingSetSize / 1048576.0, qBound(0.0, percent, 100.0));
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
            writer.finish();
            return 1;
        }
        startup.disconnectFromServer();
    }
    schedule();
    return QCoreApplication::exec();
}

}
