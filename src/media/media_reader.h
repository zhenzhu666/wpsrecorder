#pragma once
#include <QtGui/QImage>
#include <memory>
#include <vector>

namespace wpsrecorder {
struct DecodedMediaFrame {
    double time = 0;
    QImage image;
    std::vector<float> audio;
};

class MediaReader {
public:
    MediaReader();
    ~MediaReader();
    QString open(const QString& path, bool audio, bool required = true);
    QString seek(double time);
    QString next(DecodedMediaFrame& frame);
    bool available() const;
    QSize size() const;
    double duration() const;
    double fps() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class VideoTrack {
public:
    MediaReader reader;
    QString frameAt(double time, QImage& image);
    QString seek(double time);
private:
    DecodedMediaFrame next_;
    QImage current_;
    bool ended_ = false;
};

class AudioTrack {
public:
    MediaReader reader;
    QString read(qint64 start, int count, float* output);
    QString seek(double time);
private:
    DecodedMediaFrame next_;
    qint64 first_ = 0;
    qint64 previousEnd_ = 0;
    bool ended_ = false;
};
}
