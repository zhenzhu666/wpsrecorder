#pragma once
#include <QtCore/QtGlobal>
#include <array>
#include <deque>
#include <vector>

namespace wpsrecorder {
inline constexpr int audioRate = 48000;
inline constexpr int audioChannels = 2;

class AudioMixer {
public:
    qint64 position() const { return position_; }
    void push(int source, qint64 offset, const float* samples, int frames);
    std::vector<float> take(int frames);
private:
    std::array<std::deque<float>, 2> queues_;
    qint64 position_ = 0;
};
}
