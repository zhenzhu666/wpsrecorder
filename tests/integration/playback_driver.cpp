#include "media/player.h"
#include <QtWidgets/QApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <cmath>

static qint64 waitForEvents(int milliseconds) {
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < milliseconds) {
        QCoreApplication::processEvents();
        QThread::msleep(4);
    }
    return clock.elapsed();
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() < 2) return 2;
    QJsonObject result;
    for (int i = 1; i < args.size(); ++i) {
        wpsrecorder::PlayerWidget player;
        player.resize(480, 300);
        player.show();
        const auto error = player.open(args[i]);
        const auto fail = [&](const QString& operation) {
            QTextStream(stderr) << args[i] << ": " << operation << " " << player.error() << Qt::endl;
            return 1;
        };
        if (!error.isEmpty() || player.image().isNull() || player.duration() < 0.9) return fail("open");
        player.setVolume(0.02);
        if (std::abs(player.volume() - 0.02) > 0.0001) return fail("volume");
        player.seek(0.25);
        if (std::abs(player.position() - 0.25) > 0.01 || player.image().isNull()) return fail("seek");
        const auto marker = player.image().pixelColor(player.image().rect().center());
        if (marker.red() < 140 || marker.green() > 100 || marker.blue() > 100) return fail("seek marker");
        const auto rateMatches = [&](double advance, qint64 elapsedMs, double rate) {
            const double expected = qMin(elapsedMs * rate / 1000, player.duration() - 0.25);
            return std::abs(advance - expected) <= 0.025 + expected * 0.12;
        };
        player.setRate(0.5);
        player.play();
        const auto slowWaitMs = waitForEvents(155);
        player.pause();
        const double slow = player.position() - 0.25;
        const double paused = player.position();
        waitForEvents(85);
        if (player.position() != paused) return fail("position moved while paused");
        if (!rateMatches(slow, slowWaitMs, 0.5))
            return fail(QString("0.5x advanced %1 s in %2 ms").arg(slow).arg(slowWaitMs));
        player.seek(0.25);
        player.setRate(1);
        player.play();
        const auto normalWaitMs = waitForEvents(155);
        player.pause();
        const double normal = player.position() - 0.25;
        if (!rateMatches(normal, normalWaitMs, 1))
            return fail(QString("1x advanced %1 s in %2 ms").arg(normal).arg(normalWaitMs));
        player.seek(0.25);
        player.setRate(2);
        player.play();
        const auto fastWaitMs = waitForEvents(155);
        player.pause();
        const double fast = player.position() - 0.25;
        if (!rateMatches(fast, fastWaitMs, 2) || !player.error().isEmpty())
            return fail(QString("2x advanced %1 s in %2 ms").arg(fast).arg(fastWaitMs));
        if (player.audioBytesWritten() <= 0) return fail("no PCM reached Qt audio output");
        player.setRate(1);
        player.seek(player.duration() - 0.2);
        player.play();
        for (int retry = 0; retry < 20 && player.playing(); ++retry) waitForEvents(40);
        const auto tailUs = player.lastAudioPlayedUs();
        if (player.playing() || tailUs < 195000) return fail(QString("audio tail processed %1 us").arg(tailUs));
        player.showFullscreen();
        waitForEvents(30);
        if (!player.fullscreen()) return fail("fullscreen");
        player.leaveFullscreen();
        if (player.fullscreen()) return fail("restore");
        result[args[i]] = QJsonObject{{"slow", slow}, {"normal", normal}, {"fast", fast},
            {"audio_bytes", double(player.audioBytesWritten())}, {"tail_us", double(tailUs)}, {"fullscreen", true}};
    }
    QTextStream(stdout) << QJsonDocument(result).toJson(QJsonDocument::Compact) << Qt::endl;
}
