#include "audio_capture.h"
#include "audio_mixer.h"
#include "muxer.h"
#include "session.h"

#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <ks.h>
#include <ksmedia.h>
#include <wrl/client.h>
#include <cstring>
#include <vector>

extern "C" {
#include <libswresample/swresample.h>
}

namespace wpsrecorder {
namespace {
using Microsoft::WRL::ComPtr;
QString wasapiError(const char* action, HRESULT result) {
    return QString("WASAPI %1 (0x%2)").arg(QString::fromLatin1(action))
        .arg(static_cast<quint32>(result), 8, 16, QChar('0'));
}
}

struct AudioCapture::Impl {
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> reader;
    SwrContext* converter = nullptr;
    int rate = 0;
    int blockBytes = 0;
    AVSampleFormat format = AV_SAMPLE_FMT_NONE;
    bool packed24 = false;
    bool started = false;

    ~Impl() {
        if (started) client->Stop();
        swr_free(&converter);
    }

    QString open(bool loopback) {
        ComPtr<IMMDeviceEnumerator> enumerator;
        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(enumerator.GetAddressOf()));
        if (FAILED(hr)) return wasapiError("create device enumerator", hr);
        ComPtr<IMMDevice> device;
        hr = enumerator->GetDefaultAudioEndpoint(loopback ? eRender : eCapture, eConsole, device.GetAddressOf());
        if (FAILED(hr)) return wasapiError(loopback ? "open default playback device" : "open default microphone", hr);
        hr = device->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr,
                              reinterpret_cast<void**>(client.GetAddressOf()));
        if (FAILED(hr)) return wasapiError("activate audio client", hr);
        WAVEFORMATEX* raw = nullptr;
        hr = client->GetMixFormat(&raw);
        if (FAILED(hr)) return wasapiError("read endpoint format", hr);
        const std::unique_ptr<WAVEFORMATEX, decltype(&CoTaskMemFree)> wave(raw, CoTaskMemFree);
        rate = wave->nSamplesPerSec;
        blockBytes = wave->nBlockAlign;
        auto tag = wave->wFormatTag;
        DWORD mask = 0;
        if (tag == WAVE_FORMAT_EXTENSIBLE && wave->cbSize >= sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)) {
            const auto& extended = *reinterpret_cast<WAVEFORMATEXTENSIBLE*>(wave.get());
            mask = extended.dwChannelMask;
            if (extended.SubFormat == KSDATAFORMAT_SUBTYPE_PCM) tag = WAVE_FORMAT_PCM;
            if (extended.SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) tag = WAVE_FORMAT_IEEE_FLOAT;
        }
        if (tag == WAVE_FORMAT_IEEE_FLOAT && wave->wBitsPerSample == 32) format = AV_SAMPLE_FMT_FLT;
        if (tag == WAVE_FORMAT_PCM) {
            switch (wave->wBitsPerSample) {
            case 8: format = AV_SAMPLE_FMT_U8; break;
            case 16: format = AV_SAMPLE_FMT_S16; break;
            case 24: packed24 = true; [[fallthrough]];
            case 32: format = AV_SAMPLE_FMT_S32; break;
            }
        }
        if (format == AV_SAMPLE_FMT_NONE || !rate || !blockBytes || !wave->nChannels)
            return "Unsupported WASAPI endpoint format";

        AVChannelLayout input{};
        if (mask) av_channel_layout_from_mask(&input, mask);
        if (input.nb_channels != wave->nChannels) {
            av_channel_layout_uninit(&input);
            av_channel_layout_default(&input, wave->nChannels);
        }
        const AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
        int result = swr_alloc_set_opts2(&converter, &stereo, AV_SAMPLE_FMT_FLT, audioRate, &input,
                                        format, rate, 0, nullptr);
        av_channel_layout_uninit(&input);
        if (result < 0) return ffmpegError("Configure audio resampler", result);
        result = swr_init(converter);
        if (result < 0) return ffmpegError("Initialize audio resampler", result);

        hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, loopback ? AUDCLNT_STREAMFLAGS_LOOPBACK : 0,
                                2000000, 0, wave.get(), nullptr);
        if (FAILED(hr)) return wasapiError("initialize shared audio capture", hr);
        hr = client->GetService(IID_PPV_ARGS(reader.GetAddressOf()));
        return FAILED(hr) ? wasapiError("open audio capture service", hr) : QString();
    }
};

AudioCapture::AudioCapture() : impl_(std::make_unique<Impl>()) {}
AudioCapture::~AudioCapture() = default;
QString AudioCapture::open(bool loopback) { return impl_->open(loopback); }

QString AudioCapture::start() {
    const HRESULT hr = impl_->client->Start();
    if (FAILED(hr)) return wasapiError("start audio device", hr);
    impl_->started = true;
    return {};
}

QString AudioCapture::pause() {
    auto& state = *impl_;
    HRESULT hr = state.client->Stop();
    if (FAILED(hr)) return wasapiError("stop audio device", hr);
    state.started = false;
    hr = state.client->Reset();
    if (FAILED(hr)) return wasapiError("reset audio buffer", hr);
    swr_close(state.converter);
    const int result = swr_init(state.converter);
    return result < 0 ? ffmpegError("Reset audio resampler", result) : QString();
}

QString AudioCapture::drain(const std::function<void(qint64, const float*, int)>& packet) {
    auto& state = *impl_;
    for (;;) {
        UINT32 frames = 0;
        HRESULT hr = state.reader->GetNextPacketSize(&frames);
        if (FAILED(hr)) return wasapiError("read audio device", hr);
        if (!frames) return {};
        BYTE* data = nullptr;
        DWORD flags = 0;
        UINT64 qpc = 0;
        hr = state.reader->GetBuffer(&data, &frames, &flags, nullptr, &qpc);
        if (FAILED(hr)) return wasapiError("read audio buffer", hr);

        const int capacity = swr_get_out_samples(state.converter, frames);
        int count = capacity;
        std::vector<float> output;
        const auto delay = swr_get_delay(state.converter, audioRate);
        if (capacity >= 0) {
            std::vector<uint8_t> silence;
            std::vector<int32_t> expanded;
            const uint8_t* input = data;
            if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                silence.assign(size_t(frames) * state.blockBytes, state.format == AV_SAMPLE_FMT_U8 ? 128 : 0);
                input = silence.data();
            }
            if (state.packed24) {
                const size_t samples = size_t(frames) * state.blockBytes / 3;
                expanded.resize(samples);
                for (size_t i = 0; i < samples; ++i) {
                    const uint32_t packed = uint32_t(input[i * 3]) << 8 |
                        uint32_t(input[i * 3 + 1]) << 16 | uint32_t(input[i * 3 + 2]) << 24;
                    std::memcpy(&expanded[i], &packed, sizeof(packed));
                }
                input = reinterpret_cast<const uint8_t*>(expanded.data());
            }
            output.resize(size_t(capacity) * audioChannels);
            auto* target = reinterpret_cast<uint8_t*>(output.data());
            count = swr_convert(state.converter, &target, capacity, &input, frames);
        }
        hr = state.reader->ReleaseBuffer(frames);
        if (FAILED(hr)) return wasapiError("release audio buffer", hr);
        if (count < 0) return ffmpegError("Resample captured audio", count);
        const auto startNs = flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR
            ? monotonicNanos() - qint64(frames) * 1000000000 / state.rate
            : qint64(qpc) * 100;
        if (count) packet(startNs - delay * 1000000000 / audioRate, output.data(), count);
    }
}
}
