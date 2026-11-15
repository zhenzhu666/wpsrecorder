#include "control_channel.h"
#include "support/settings.h"
extern "C" {
#include <libavutil/log.h>
}
#include <QtCore/QCommandLineParser>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QRegularExpression>
#include <QtCore/QTextStream>
#include <QtCore/QUuid>
#include <limits>

using namespace wpsrecorder;
namespace {
int error(const QString& message) {
    QTextStream(stderr) << message << Qt::endl;
    return 1;
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
#ifdef WPSRECORDER_TEST_CLI
    constexpr bool synthetic = true;
    const QString nameSpace = qEnvironmentVariable("WPSRECORDER_TEST_NAMESPACE");
    if (!nameSpace.isEmpty() && !QRegularExpression("^[A-Za-z0-9-]{1,32}$").match(nameSpace).hasMatch())
        return error("Invalid test namespace");
    app.setApplicationName("wpsrecorder-phase3-test" + (nameSpace.isEmpty() ? QString() : "-" + nameSpace));
#else
    constexpr bool synthetic = false;
    app.setApplicationName("wpsrecorder");
#endif
    app.setApplicationVersion(WPSRECORDER_VERSION);
    av_log_set_level(AV_LOG_ERROR);
    QCommandLineParser parser;
    parser.addOptions({
        {"version", "Print the version"},
        {"record", "Record and wait for finalization"},
        {QStringList{"pick-display", "pick-target"}, "Request capture consent through the Windows picker"},
        {"window", "Window handle in decimal or 0x-prefixed hexadecimal", "hwnd"},
        {"region", "Primary display region in physical pixels", "x,y,width,height"},
        {"snapshot", "Save one scoped PNG screenshot"},
        {"start", "Start background recording"},
        {"stop", "Stop recording and finalize output"},
        {"status", "Print recording status as JSON"},
        {"duration", "Timed recording length", "seconds"},
        {"countdown", "Delay before capture (0, 3 or 5 seconds)", "seconds", "0"},
        {"output", "Output file path", "file"},
        {"res", "Output resolution", "WxH", "1920x1080"},
        {"fps", "Output frame rate", "fps", "30"},
        {"bitrate", "Target bitrate", "kbps"},
        {"audio", "Audio source", "source", "none"},
        {"worker-channel", "Internal startup channel", "name"},
    });
    if (synthetic) {
        parser.addOption(QCommandLineOption("pause"));
        parser.addOption(QCommandLineOption("resume"));
        parser.addOption(QCommandLineOption("active-shot"));
        parser.addOption(QCommandLineOption("view"));
    }
    if (!parser.parse(app.arguments())) return error(parser.errorText());
    if (!parser.positionalArguments().isEmpty()) return error("Unexpected positional arguments");
    QString action;
    QStringList actions{"version", "record", "start", "stop", "status", "snapshot"};
    if (synthetic) actions << "pause" << "resume" << "active-shot" << "view";
    for (const auto& name : actions) {
        if (!parser.isSet(name)) continue;
        if (!action.isEmpty()) return error("Choose exactly one action");
        action = name;
    }
    if (action.isEmpty()) return error("Choose --version, --record, --start, --stop or --status");
    const auto names = parser.optionNames();
    for (const QString& name : names) {
        if (names.count(name) != 1) return error(QString("Repeated option: --%1").arg(name));
    }
    if (parser.isSet("worker-channel") && action != "start") return error("Invalid worker invocation");
    const bool pickDisplay = parser.isSet("pick-display");
    if (pickDisplay && action != "record" && action != "snapshot" && !parser.isSet("worker-channel"))
        return error("--pick-display requires --record or --snapshot");
    if (action == "version") {
        QTextStream(stdout) << app.applicationVersion() << Qt::endl;
        return 0;
    }
    if (action == "stop" || action == "status" || action == "pause" || action == "resume" || action == "view") {
        const QJsonObject reply = requestWorker(action.toLatin1());
        if (reply.contains("error")) return error(reply["error"].toString());
        if (action == "status" || action == "view")
            QTextStream(stdout) << QJsonDocument(reply).toJson(QJsonDocument::Compact) << Qt::endl;
        return 0;
    }

    if (action == "active-shot") {
        if (parser.value("output").isEmpty()) return error("Provide --output");
        const auto path = QDir::current().absoluteFilePath(parser.value("output"));
        const auto reply = requestWorker("shot " + path.toUtf8().toBase64());
        return reply.contains("error") ? error(reply["error"].toString()) : 0;
    }

    RecordingOptions options;
    if (parser.isSet("window") && parser.isSet("region")) return error("Choose --window or --region");
    if (parser.isSet("window")) {
        options.target = "window";
        const auto handle = parser.value("window");
        options.windowId = handle.toULongLong(nullptr, handle.startsWith("0x", Qt::CaseInsensitive) ? 16 : 10);
    } else if (parser.isSet("region")) {
        static const QRegularExpression rectangle(R"(^([0-9]+),([0-9]+),([0-9]+),([0-9]+)$)");
        const auto match = rectangle.match(parser.value("region"));
        if (!match.hasMatch()) return error("Region must have the form x,y,width,height");
        int edges[4]{};
        for (int i = 0; i < 4; ++i) {
            bool ok = false;
            edges[i] = match.captured(i + 1).toInt(&ok);
            if (!ok) return error("Region coordinate is out of range");
        }
        if (edges[2] <= 0 || edges[3] <= 0 ||
            qint64(edges[0]) + edges[2] > std::numeric_limits<int>::max() ||
            qint64(edges[1]) + edges[3] > std::numeric_limits<int>::max())
            return error("Region dimensions are invalid");
        options.target = "region";
        options.region = QRect(edges[0], edges[1], edges[2], edges[3]);
    }
    if (const auto invalid = validateCaptureTarget(options); !invalid.isEmpty()) return error(invalid);
    if (action == "snapshot") {
        if (parser.value("output").isEmpty()) return error("Provide a PNG path with --output");
        options.output = QDir::current().absoluteFilePath(parser.value("output"));
        const auto result = captureScreenshot(options, synthetic, pickDisplay);
        return result.isEmpty() ? 0 : error(result);
    }
    bool countdownOk = false;
    options.countdownSeconds = parser.value("countdown").toInt(&countdownOk);
    if (!countdownOk) return error("Countdown must be 0, 3 or 5 seconds");
    if (action == "record") {
        if (!parser.isSet("duration")) return error("--record requires --duration");
        options.durationSeconds = parser.value("duration").toDouble();
    } else if (parser.isSet("duration")) {
        return error("--duration is only valid with --record");
    }
    const auto output = parser.value("output");
    if (output.isEmpty()) {
        const auto directory = synthetic ? QString() : loadSettings(settingsPath()).outputDirectory;
        if (directory.isEmpty()) return error("Provide --output; no output directory is configured");
        options.output = QDir(directory).absoluteFilePath("recording-" + QUuid::createUuid().toString(QUuid::Id128) + ".mp4");
    } else {
        options.output = QDir::current().absoluteFilePath(output);
    }
    options.container = QFileInfo(options.output).suffix().toLower();
    options.audio = parser.value("audio");
    options.fps = parser.value("fps").toDouble();
    if (parser.isSet("bitrate")) options.bitrateKbps = parser.value("bitrate").toDouble();
    const auto resolution = QRegularExpression(R"(^(\d+)x(\d+)$)").match(parser.value("res"));
    if (!resolution.hasMatch()) return error("Resolution must have the form WxH");
    options.width = resolution.captured(1).toInt();
    options.height = resolution.captured(2).toInt();

    if (action == "record" || parser.isSet("worker-channel"))
        return runWorker(options, parser.value("worker-channel"), synthetic, pickDisplay);
    if (const QString invalid = validateOptions(options); !invalid.isEmpty()) return error(invalid);
    QStringList workerArgs{"--start", "--output", options.output, "--res", parser.value("res"),
                           "--fps", parser.value("fps"), "--audio", options.audio};
    workerArgs << "--countdown" << QString::number(options.countdownSeconds);
    if (options.bitrateKbps) workerArgs << "--bitrate" << parser.value("bitrate");
    if (parser.isSet("window")) workerArgs << "--window" << parser.value("window");
    if (parser.isSet("region")) workerArgs << "--region" << parser.value("region");
    const QJsonObject reply = launchWorker(workerArgs);
    return reply.contains("error") ? error(reply["error"].toString()) : 0;
}
