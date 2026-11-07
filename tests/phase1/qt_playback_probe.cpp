// Backend characterization only, not the product player or an audible-quality test.
#include <QtWidgets/QApplication>
#include <QtMultimedia/QMediaPlayer>
#include <QtMultimedia/QVideoProbe>
#include <QtMultimedia/QVideoFrame>
#include <QtMultimediaWidgets/QVideoWidget>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <cstdio>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (argc != 3) return 64;
    const QString output = QString::fromLocal8Bit(argv[2]);
    if (QFile::exists(output)) return 65;
    QMediaPlayer player;
    QVideoWidget video;
    video.resize(320, 180);
    video.setAttribute(Qt::WA_DontShowOnScreen);
    video.show();
    player.setVideoOutput(&video);
    player.setVolume(5);
    QVideoProbe probe;
    const bool attached = probe.setSource(&player);
    int frames = 0, step = 0;
    qint64 startTime = 0, basePosition = 0, pausePosition = 0;
    bool paused = false, seeked = false, fast = false, slow = false;
    qint64 fastDelta = 0, slowDelta = 0;
    QElapsedTimer clock;
    clock.start();
    QObject::connect(&probe, &QVideoProbe::videoFrameProbed,
        [&](const QVideoFrame& frame) { if (frame.isValid()) ++frames; });
    QTimer tick;
    auto finish = [&](bool pass, const QString& reason) {
        tick.stop();
        const QJsonObject info{
            {"pass", pass}, {"reason", reason}, {"error", player.errorString()},
            {"error_code", static_cast<int>(player.error())}, {"media_status", static_cast<int>(player.mediaStatus())},
            {"probe_attached", attached}, {"frames", frames}, {"duration_ms", player.duration()},
            {"pause", paused}, {"seek", seeked}, {"rate_2x", fast}, {"rate_0_5x", slow},
            {"fast_delta_ms", fastDelta}, {"slow_delta_ms", slowDelta},
            {"position_ms", player.position()}, {"elapsed_ms", clock.elapsed()},
            {"scope", "hidden video surface; audio quality/fullscreen UI not checked"}
        };
        QFile file(output);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) { app.exit(66); return; }
        file.write(QJsonDocument(info).toJson());
        file.close();
        player.stop();
        app.exit(pass ? 0 : 2);
    };
    QObject::connect(&tick, &QTimer::timeout, [&] {
        const qint64 now = clock.elapsed();
        if (player.error() != QMediaPlayer::NoError) { finish(false, "backend error"); return; }
        if (now > 20000) { finish(false, "no verified video playback within 20 seconds"); return; }
        if (step == 0 && frames > 3 && player.position() >= 800) {
            player.pause(); startTime = now; pausePosition = player.position(); step = 1;
        } else if (step == 1 && now - startTime >= 350) {
            paused = player.state() == QMediaPlayer::PausedState && qAbs(player.position() - pausePosition) <= 100;
            player.setPosition(4000); startTime = now; step = 2;
        } else if (step == 2 && now - startTime >= 300) {
            seeked = player.isSeekable() && qAbs(player.position() - 4000) <= 250;
            player.setPlaybackRate(2.0); player.play(); startTime = now; basePosition = player.position(); step = 3;
        } else if (step == 3 && now - startTime >= 1100) {
            fastDelta = player.position() - basePosition;
            fast = player.playbackRate() == 2.0 && fastDelta >= 1500 && fastDelta <= 3000;
            player.setPlaybackRate(0.5); startTime = now; basePosition = player.position(); step = 4;
        } else if (step == 4 && now - startTime >= 1100) {
            slowDelta = player.position() - basePosition;
            slow = player.playbackRate() == 0.5 && slowDelta >= 200 && slowDelta <= 1000;
            finish(paused && seeked && fast && slow && frames > 3, "transport and decoded-frame checks finished");
        }
    });
    player.setMedia(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));
    player.play();
    tick.start(50);
    return app.exec();
}
