#pragma once
#include "media_reader.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QTimer>
#include <QtWidgets/QDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtMultimedia/QAudioOutput>

namespace wpsrecorder {
class PlayerWidget : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(PlayerWidget)
public:
    explicit PlayerWidget(QWidget* parent = nullptr);
    QString open(const QString& path);
    void play();
    void pause();
    void seek(double seconds);
    void setRate(double rate);
    void setVolume(double volume);
    void showFullscreen();
    void leaveFullscreen();
    bool fullscreen() const { return full_.isVisible(); }
    double position() const { return position_; }
    double duration() const { return duration_; }
    double volume() const { return volume_; }
    const QImage& image() const { return image_; }
    QString error() const { return error_; }
    QString path() const { return path_; }
    qint64 audioBytesWritten() const { return audioBytesWritten_; }
    qint64 lastAudioPlayedUs() const { return lastAudioPlayedUs_; }
    bool playing() const { return clock_.isValid(); }

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void tick();
    void refresh();
    void present();
    void startAudio();
    QString pumpAudio();
    void stopAudio();
    void fail(const QString& error);
    std::unique_ptr<VideoTrack> video_;
    std::unique_ptr<AudioTrack> audioTrack_;
    std::unique_ptr<QAudioOutput> audio_;
    QIODevice* audioDevice_ = nullptr;
    QByteArray pcm_;
    QImage image_;
    QString path_, error_, audioWarning_;
    bool hasAudio_ = false;
    double duration_ = 0, position_ = 0, anchor_ = 0, rate_ = 1, volume_ = 0.5;
    qint64 generatedAudio_ = 0, audioBytesWritten_ = 0, lastAudioPlayedUs_ = 0;
    QElapsedTimer clock_;
    QTimer timer_;
    QLabel picture_, time_, notice_;
    QDialog full_{this};
    QLabel fullPicture_;
    QSlider slider_{Qt::Horizontal};
    QPushButton play_{tr("Play")};
};
}
