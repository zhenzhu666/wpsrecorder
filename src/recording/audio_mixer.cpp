#include "audio_mixer.h"
#include <algorithm>

namespace wpsrecorder {
void AudioMixer::push(int source, qint64 offset, const float* samples, int frames) {
    if (offset < position_) {
        const int stale = int(qMin<qint64>(frames, position_ - offset));
        samples += stale * audioChannels;
        frames -= stale;
        offset += stale;
    }
    const qint64 gap = offset - position_;
    if (frames <= 0 || gap > 2 * audioRate) return;
    auto& queue = queues_[source];
    const auto start = size_t(gap) * audioChannels;
    const auto count = size_t(frames) * audioChannels;
    if (queue.size() < start + count) queue.resize(start + count);
    std::copy_n(samples, count, queue.begin() + start);
}

std::vector<float> AudioMixer::take(int frames) {
    std::vector<float> mixed(size_t(frames) * audioChannels);
    for (auto& queue : queues_) {
        const auto count = qMin(queue.size(), mixed.size());
        for (size_t i = 0; i < count; ++i) mixed[i] += queue[i];
        queue.erase(queue.begin(), queue.begin() + count);
    }
    for (float& sample : mixed) sample = std::clamp(sample, -1.0f, 1.0f);
    position_ += frames;
    return mixed;
}
}
