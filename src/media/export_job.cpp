#include "export_job.h"
#include "media_reader.h"
#include "recording/audio_mixer.h"
#include "recording/compositor.h"
#include "recording/encoder.h"
#include "recording/format_profile.h"
#include "support/output_file.h"
#include <QtCore/QFileInfo>
#include <algorithm>
#include <cmath>

namespace wpsrecorder {
QString exportMedia(const QList<EditClip>& clips, const QString& output) {
    if (clips.isEmpty()) return "Add at least one source interval";
    if (const auto error = validateOutputPath(output); !error.isEmpty()) return error;
    RecordingOptions options;
    options.output = output;
    options.container = QFileInfo(output).suffix().toLower();
    const auto* profile = formatProfile(options.container);
    if (!profile) return "Choose MP4, MOV, AVI, FLV or WAV";
    const bool videoOutput = profile->video != AV_CODEC_ID_NONE;

    const auto frameBoundary = [&](double seconds) {
        return qint64(std::ceil(seconds * options.fps - 0.0000001));
    };
    bool hasAudio = false;
    double validatedEnd = 0;
    for (int i = 0; i < clips.size(); ++i) {
        const auto& clip = clips[i];
        MediaReader video;
        MediaReader audio;
        if (const auto error = video.open(clip.path, false, videoOutput); !error.isEmpty()) return error;
        if (const auto error = audio.open(clip.path, true, false); !error.isEmpty()) return error;
        hasAudio |= audio.available();
        if (!video.available() && !audio.available()) return "Input has no audio or video";
        const double duration = video.available() ? video.duration() : audio.duration();
        if (const auto error = validateEditRange(clip.start, clip.end, duration); !error.isEmpty()) return error;
        if (videoOutput && i == 0) {
            const auto size = video.size();
            options.width = qMax(2, size.width() & ~1);
            options.height = qMax(2, size.height() & ~1);
            options.fps = qBound(1.0, video.fps(), 120.0);
        }
        const auto prior = frameBoundary(validatedEnd);
        validatedEnd += clip.end - clip.start;
        if (videoOutput && frameBoundary(validatedEnd) <= prior)
            return "An interval is too short to appear in any output frame. Enlarge the interval.";
    }
    if (!videoOutput && !hasAudio) return "No audio track to export as WAV";
    options.audio = hasAudio ? "mix" : "none";
    VideoWriter writer;
    if (const auto error = writer.open(options); !error.isEmpty()) return error;

    const int block = writer.audioFrameSize();
    std::vector<float> pcm(size_t(block) * audioChannels);
    int pending = 0;
    double offset = 0;
    qint64 nextFrame = 0;
    qint64 nextSample = 0;
    const QSize canvas(options.width, options.height);
    const auto render = [&]() -> QString {
        for (const auto& clip : clips) {
            VideoTrack video;
            AudioTrack audio;
            if (videoOutput) {
                if (const auto error = video.reader.open(clip.path, false); !error.isEmpty()) return error;
                if (clip.start > 0) {
                    if (!video.seek(clip.start).isEmpty()) {
                        if (const auto error = video.reader.open(clip.path, false); !error.isEmpty()) return error;
                    }
                }
            }
            if (hasAudio) {
                if (const auto error = audio.reader.open(clip.path, true, false); !error.isEmpty()) return error;
                if (clip.start > 0.25 && !audio.seek(clip.start - 0.25).isEmpty()) {
                    if (const auto error = audio.reader.open(clip.path, true, false); !error.isEmpty()) return error;
                }
            }
            const double end = offset + clip.end - clip.start;
            const auto segmentStart = qRound64(offset * audioRate);
            const auto sourceStart = qRound64(clip.start * audioRate);
            const auto sampleLimit = qRound64(end * audioRate);
            const auto audioUntil = [&](qint64 limit) -> QString {
                if (!hasAudio) return {};
                while (nextSample < limit) {
                    const auto count = int(qMin<qint64>(limit - nextSample, block - pending));
                    if (const auto error = audio.read(sourceStart + nextSample - segmentStart, count,
                            pcm.data() + pending * audioChannels); !error.isEmpty()) return error;
                    pending += count;
                    nextSample += count;
                    if (pending == block) {
                        if (const auto error = writer.writeAudio(pcm.data(), block); !error.isEmpty()) return error;
                        pending = 0;
                    }
                }
                return {};
            };
            if (videoOutput) {
                const auto frameLimit = frameBoundary(end);
                while (nextFrame < frameLimit) {
                    QImage image;
                    const double time = clip.start + qMax(0.0, nextFrame / options.fps - offset);
                    if (const auto error = video.frameAt(time, image); !error.isEmpty()) return error;
                    if (const auto error = writer.write(composeFrame(image, {}, canvas)); !error.isEmpty()) return error;
                    ++nextFrame;
                    const auto limit = qMin(sampleLimit, qRound64(nextFrame * audioRate / options.fps));
                    if (const auto error = audioUntil(limit); !error.isEmpty()) return error;
                }
            }
            if (const auto error = audioUntil(sampleLimit); !error.isEmpty()) return error;
            offset = end;
        }
        return pending ? writer.writeAudio(pcm.data(), pending) : QString();
    };
    const auto error = render();
    const auto trailer = writer.finish(error.isEmpty());
    if (!error.isEmpty() || !trailer.isEmpty())
        return (error.isEmpty() ? trailer : error) + "; inspect the partial file: " + partialOutputPath(output);
    return {};
}
}
