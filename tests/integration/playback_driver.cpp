#include "media/player.h"
#include <QtWidgets/QApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <cmath>

static void waitForEvents(int milliseconds) {
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < milliseconds) {
        QCoreApplication::processEvents();
        QThread::msleep(4);
    }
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
        player.setRate(0.5);
        player.play();
        waitForEvents(155);
        player.pause();
        const double slow = player.position() - 0.25;
        const double paused = player.position();
        waitForEvents(85);
        if (slow < 0.025 || slow > 0.15 || player.position() != paused) return fail("slow or pause");
        player.seek(0.25);
        player.setRate(1);
        player.play();
        waitForEvents(155);
        player.pause();
        const double normal = player.position() - 0.25;
        player.seek(0.25);
        player.setRate(2);
        player.play();
        waitForEvents(155);
        player.pause();
        const double fast = player.position() - 0.25;
        if (normal <= slow || fast <= normal * 1.25 || !player.error().isEmpty()) return fail("speed");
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
