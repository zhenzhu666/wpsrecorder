#include "player.h"
#include "gui/gui_text.h"
#include "recording/audio_mixer.h"
#include <QtCore/QSignalBlocker>
#include <QtMultimedia/QAudioDeviceInfo>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <cmath>

namespace wpsrecorder {
PlayerWidget::PlayerWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    picture_.setMinimumSize(320, 180);
    picture_.setAlignment(Qt::AlignCenter);
    picture_.setStyleSheet("background:#111");
    picture_.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    layout->addWidget(&picture_, 1);
    slider_.setRange(0, 10000);
    layout->addWidget(&slider_);
    auto* controls = new QHBoxLayout;
    controls->addWidget(&play_);
    controls->addWidget(&time_);
    auto* speeds = new QComboBox(this);
    speeds->addItem("0.5×", 0.5);
    speeds->addItem("1×", 1.0);
    speeds->addItem("2×", 2.0);
    speeds->setCurrentIndex(1);
    controls->addWidget(speeds);
    controls->addWidget(new QLabel(tr("Volume"), this));
    auto* volume = new QSlider(Qt::Horizontal, this);
    volume->setRange(0, 100);
    volume->setValue(50);
    controls->addWidget(volume);
    auto* full = new QPushButton(tr("Fullscreen"), this);
    controls->addWidget(full);
    layout->addLayout(controls);
    layout->addWidget(&notice_);
    notice_.setWordWrap(true);
    notice_.setTextFormat(Qt::PlainText);

    full_.setWindowTitle(tr("Preview · Esc to exit"));
    auto* fullLayout = new QVBoxLayout(&full_);
    fullLayout->setContentsMargins(0, 0, 0, 0);
    fullPicture_.setAlignment(Qt::AlignCenter);
    fullPicture_.setStyleSheet("background:black");
    fullPicture_.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    fullLayout->addWidget(&fullPicture_);
    connect(full, &QPushButton::clicked, this, &PlayerWidget::showFullscreen);
    connect(&play_, &QPushButton::clicked, this, [this] {
        if (clock_.isValid()) pause();
        else play();
    });
    connect(&slider_, &QSlider::sliderReleased, this, [this] {
        seek(duration_ * slider_.value() / slider_.maximum());
    });
    connect(&slider_, &QSlider::valueChanged, this, [this](int value) {
        if (!slider_.isSliderDown()) seek(duration_ * value / slider_.maximum());
    });
    connect(volume, &QSlider::valueChanged, this, [this](int value) { setVolume(value / 100.0); });
    connect(speeds, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this, speeds](int index) { setRate(speeds->itemData(index).toDouble()); });
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(12);
    connect(&timer_, &QTimer::timeout, this, &PlayerWidget::tick);
    refresh();
}

QString PlayerWidget::open(const QString& path) {
    pause();
    auto video = std::make_unique<VideoTrack>();
    if (const auto error = video->reader.open(path, false); !error.isEmpty()) return error;
    MediaReader audio;
    if (const auto error = audio.open(path, true, false); !error.isEmpty()) return error;
    const double duration = video->reader.duration();
    if (!std::isfinite(duration) || duration <= 0) return "Video duration is unavailable";
    QImage first;
    if (const auto error = video->frameAt(0, first); !error.isEmpty()) return error;
    video_ = std::move(video);
    image_ = std::move(first);
    hasAudio_ = audio.available();
    duration_ = duration;
    path_ = path;
    error_.clear();
    audioWarning_.clear();
    position_ = 0;
    audioBytesWritten_ = 0;
    refresh();
    present();
    return {};
}

void PlayerWidget::play() {
    if (!video_ || clock_.isValid()) return;
    if (position_ >= duration_) seek(0);
    if (!error_.isEmpty()) return;
    anchor_ = position_;
    startAudio();
    if (!error_.isEmpty()) return;
    clock_.start();
    timer_.start();
    refresh();
}

void PlayerWidget::pause() {
    timer_.stop();
    clock_.invalidate();
    stopAudio();
    refresh();
}

void PlayerWidget::seek(double seconds) {
    if (!video_) return;
    const bool resume = clock_.isValid();
    pause();
    const double target = qBound(0.0, seconds, duration_);
    auto video = std::make_unique<VideoTrack>();
    if (const auto error = video->reader.open(path_, false); !error.isEmpty()) {
        fail(error);
        return;
    }
    if (target > 0 && !video->seek(qMax(0.0, target - 0.002)).isEmpty()) {
        if (const auto error = video->reader.open(path_, false); !error.isEmpty()) {
            fail(error);
            return;
        }
    }
    if (const auto error = video->frameAt(target, image_); !error.isEmpty()) {
        fail(error);
        return;
    }
    video_ = std::move(video);
    position_ = target;
    error_.clear();
    refresh();
    present();
    if (resume) play();
}

void PlayerWidget::setRate(double rate) {
    if (rate != 0.5 && rate != 1 && rate != 2) return;
    const bool resume = clock_.isValid();
    if (resume) pause();
    rate_ = rate;
    if (resume) play();
}

void PlayerWidget::setVolume(double volume) {
    volume_ = qBound(0.0, volume, 1.0);
    if (audio_) audio_->setVolume(volume_);
}

void PlayerWidget::showFullscreen() {
    if (image_.isNull()) return;
    full_.showFullScreen();
    present();
    QTimer::singleShot(0, this, &PlayerWidget::present);
}

void PlayerWidget::leaveFullscreen() { full_.reject(); }

void PlayerWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    present();
}

void PlayerWidget::present() {
    if (image_.isNull()) return;
    picture_.setPixmap(QPixmap::fromImage(image_.scaled(picture_.size(), Qt::KeepAspectRatio,
                                                        Qt::SmoothTransformation)));
    if (fullscreen())
        fullPicture_.setPixmap(QPixmap::fromImage(image_.scaled(fullPicture_.size(), Qt::KeepAspectRatio,
                                                                Qt::SmoothTransformation)));
}

void PlayerWidget::refresh() {
    play_.setEnabled(video_ != nullptr);
    slider_.setEnabled(video_ != nullptr);
    play_.setText(clock_.isValid() ? tr("Pause") : tr("Play"));
    time_.setText(tr("%1 / %2 s").arg(position_, 0, 'f', 2).arg(duration_, 0, 'f', 2));
    showDiagnostic(notice_, error_, audioWarning_);
    if (!slider_.isSliderDown()) {
        const QSignalBlocker blocked(&slider_);
        slider_.setValue(duration_ > 0 ? qRound(slider_.maximum() * position_ / duration_) : 0);
    }
}

void PlayerWidget::startAudio() {
    audioWarning_.clear();
    lastAudioPlayedUs_ = 0;
    if (!hasAudio_) return;
    QAudioFormat format;
    format.setCodec("audio/pcm");
    format.setChannelCount(audioChannels);
    format.setSampleRate(audioRate);
    format.setSampleSize(16);
    format.setSampleType(QAudioFormat::SignedInt);
    format.setByteOrder(QAudioFormat::LittleEndian);
    const auto device = QAudioDeviceInfo::defaultOutputDevice();
    if (device.isNull() || !device.isFormatSupported(format)) {
        audioWarning_ = tr("No compatible audio output device");
        return;
    }

    audioTrack_ = std::make_unique<AudioTrack>();
    if (const auto error = audioTrack_->reader.open(path_, true); !error.isEmpty()) {
        fail(error);
        return;
    }
    if (anchor_ > 0.25 && !audioTrack_->seek(anchor_ - 0.25).isEmpty()) {
        if (const auto error = audioTrack_->reader.open(path_, true); !error.isEmpty()) {
            fail(error);
            return;
        }
    }
    audio_ = std::make_unique<QAudioOutput>(device, format);
    audio_->setBufferSize(audioRate * audioChannels * int(sizeof(qint16)) / 12);
    audio_->setVolume(volume_);
    audioDevice_ = audio_->start();
    if (!audioDevice_ || audio_->error() == QAudio::OpenError) {
        stopAudio();
        audioWarning_ = tr("Could not start audio output");
    }
}

QString PlayerWidget::pumpAudio() {
    if (!audioDevice_) return {};
    if (audio_->state() == QAudio::StoppedState) {
        stopAudio();
        audioWarning_ = tr("Audio output stopped");
        return {};
    }
    constexpr int bytesPerFrame = audioChannels * sizeof(qint16);
    const int room = audio_->bytesFree() / bytesPerFrame;
    if (room <= 0) return {};
    if (pcm_.isEmpty()) {
        const auto total = qMax<qint64>(0, qRound64((duration_ - anchor_) * audioRate / rate_));
        const int frames = int(qMin<qint64>(qMin(room, 2048), total - generatedAudio_));
        if (frames <= 0) return {};
        const qint64 first = qint64(generatedAudio_ * rate_);
        const qint64 last = qint64((generatedAudio_ + frames - 1) * rate_);
        std::vector<float> input(size_t(last - first + 1) * audioChannels);
        if (const auto error = audioTrack_->read(qRound64(anchor_ * audioRate) + first,
                int(last - first + 1), input.data()); !error.isEmpty()) return error;
        pcm_.resize(frames * bytesPerFrame);
        auto* output = reinterpret_cast<qint16*>(pcm_.data());
        for (int i = 0; i < frames; ++i) {
            const auto source = qint64((generatedAudio_ + i) * rate_) - first;
            for (int ch = 0; ch < audioChannels; ++ch)
                *output++ = qBound(-32768, qRound(input[source * audioChannels + ch] * 32768), 32767);
        }
        generatedAudio_ += frames;
    }
    const auto sent = audioDevice_->write(pcm_.constData(), qMin(pcm_.size(), room * bytesPerFrame));
    if (sent < 0) return "Could not write decoded audio";
    audioBytesWritten_ += sent;
    pcm_.remove(0, int(sent));
    return {};
}

void PlayerWidget::stopAudio() {
    audioDevice_ = nullptr;
    if (audio_) {
        lastAudioPlayedUs_ = audio_->processedUSecs();
        audio_->reset();
    }
    audio_.reset();
    audioTrack_.reset();
    pcm_.clear();
    generatedAudio_ = 0;
}

void PlayerWidget::fail(const QString& error) {
    error_ = error;
    pause();
}

void PlayerWidget::tick() {
    if (const auto error = pumpAudio(); !error.isEmpty()) {
        fail(error);
        return;
    }
    const double played = clock_.nsecsElapsed() / 1e9;
    position_ = qMin(duration_, anchor_ + played * rate_);
    QImage frame;
    if (const auto error = video_->frameAt(position_, frame); !error.isEmpty()) {
        fail(error);
        return;
    }
    if (image_.cacheKey() != frame.cacheKey()) {
        image_ = std::move(frame);
        present();
    }
    const double total = (duration_ - anchor_) / rate_;
    const bool audioPending = audioDevice_ && (!pcm_.isEmpty() ||
        generatedAudio_ < qRound64(total * audioRate) || audio_->state() == QAudio::ActiveState);
    if (position_ >= duration_ && (!audioPending || played > total + 0.5)) pause();
    else refresh();
}
}
