#include "control_channel.h"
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
    app.setApplicationName("wpsrecorder-phase3-test");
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
        {"pick-display", "Request screen capture consent through the Windows picker"},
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
    }
    if (!parser.parse(app.arguments())) return error(parser.errorText());
    if (!parser.positionalArguments().isEmpty()) return error("Unexpected positional arguments");
    QString action;
    QStringList actions{"version", "record", "start", "stop", "status"};
    if (synthetic) actions << "pause" << "resume";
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
    if (pickDisplay && action != "record" && !parser.isSet("worker-channel"))
        return error("--pick-display requires --record");
    if (action == "version") {
        QTextStream(stdout) << app.applicationVersion() << Qt::endl;
        return 0;
    }
    if (action == "stop" || action == "status" || action == "pause" || action == "resume") {
        const QJsonObject reply = requestWorker(action.toLatin1());
        if (reply.contains("error")) return error(reply["error"].toString());
        if (action == "status")
            QTextStream(stdout) << QJsonDocument(reply).toJson(QJsonDocument::Compact) << Qt::endl;
        return 0;
    }

    RecordingOptions options;
    bool countdownOk = false;
    options.countdownSeconds = parser.value("countdown").toInt(&countdownOk);
    if (!countdownOk) return error("Countdown must be 0, 3 or 5 seconds");
    if (action == "record") {
        if (!parser.isSet("duration")) return error("--record requires --duration");
        options.durationSeconds = parser.value("duration").toDouble();
    } else if (parser.isSet("duration")) {
        return error("--duration is only valid with --record");
    }
    if (parser.value("output").isEmpty()) return error("Provide --output; no output directory is configured");
    options.output = QDir::current().absoluteFilePath(parser.value("output"));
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
    const QJsonObject reply = launchWorker(workerArgs);
    return reply.contains("error") ? error(reply["error"].toString()) : 0;
}
