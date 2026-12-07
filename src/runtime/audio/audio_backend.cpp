// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "audio_backend.hpp"
#include "resample.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#if defined(__linux__)
#    include <alsa/asoundlib.h>
#elif defined(_WIN32)
#    include <audioclient.h>
#    include <mmdeviceapi.h>
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>

#    ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#        define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#    endif
#    ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#        define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#    endif

const GUID KSDATAFORMAT_SUBTYPE_IEEE_FLOAT_QBX = {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};

#elif defined(__APPLE__)
#    include <AudioToolbox/AudioToolbox.h>
#    include <CoreAudio/CoreAudio.h>
#endif

namespace QBX {
    namespace Audio {

#if defined(__linux__)

        namespace {

            void SilentAlsaErrorHandler(const char *, int, const char *, int, const char *, ...) {}

            struct ScopedAlsaErrorSilencer {
                std::lock_guard<std::mutex> lock;

                explicit ScopedAlsaErrorSilencer(std::mutex &mutex) : lock(mutex) {
                    snd_lib_error_set_handler(&SilentAlsaErrorHandler);
                }

                ~ScopedAlsaErrorSilencer() {
                    snd_lib_error_set_handler(nullptr);
                }
            };

            std::mutex &AlsaErrorMutex() {
                static std::mutex mutex;
                return mutex;
            }

        } // namespace

        class AlsaBackend : public OutputBackend {
          public:
            AlsaBackend() = default;

            ~AlsaBackend() override {
                Shutdown();
            }

            bool Initialize() override {
                if (handle) {
                    return true;
                }

                uint32_t rate = 44100;
                {
                    ScopedAlsaErrorSilencer silencer(AlsaErrorMutex());

                    int err = snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
                    if (err < 0) {
                        return false;
                    }

                    snd_pcm_hw_params_t *params = nullptr;
                    snd_pcm_hw_params_malloc(&params);
                    snd_pcm_hw_params_any(handle, params);
                    snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
                    snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_FLOAT_LE);
                    snd_pcm_hw_params_set_channels(handle, params, 2);

                    int dir = 0;
                    snd_pcm_hw_params_set_rate_near(handle, params, &rate, &dir);
                    snd_pcm_uframes_t bufferFrames = 2048;
                    snd_pcm_hw_params_set_buffer_size_near(handle, params, &bufferFrames);

                    err = snd_pcm_hw_params(handle, params);
                    snd_pcm_hw_params_free(params);
                    if (err < 0) {
                        snd_pcm_close(handle);
                        handle = nullptr;
                        return false;
                    }

                    err = snd_pcm_prepare(handle);
                    if (err < 0) {
                        snd_pcm_close(handle);
                        handle = nullptr;
                        return false;
                    }
                }

                actualSampleRate = rate;

                running = true;
                periodFrames = 1024;
                thread = std::thread(&AlsaBackend::ThreadLoop, this);
                return true;
            }

            void Shutdown() override {
                running = false;
                if (thread.joinable()) {
                    thread.join();
                }
                if (handle) {
                    snd_pcm_drain(handle);
                    snd_pcm_close(handle);
                    handle = nullptr;
                }
            }

            bool IsReady() const override {
                return handle != nullptr;
            }

            uint32_t SampleRate() const override {
                return actualSampleRate;
            }

            void SetCallback(RenderCallback cb, void *userData) override {
                callback = cb;
                callbackUserData = userData;
            }

          private:
            snd_pcm_t *handle = nullptr;
            std::atomic<bool> running{false};
            std::thread thread;
            uint32_t actualSampleRate = 44100;
            snd_pcm_uframes_t periodFrames = 1024;

            RenderCallback callback = nullptr;
            void *callbackUserData = nullptr;

            void ThreadLoop() {
                std::vector<float> mixBuffer(periodFrames * 2, 0.0f);
                std::vector<float> resampleBuffer;
                const uint32_t hwRate = actualSampleRate > 0 ? actualSampleRate : 44100;
                const uint32_t mixFrames =
                    (hwRate == 44100) ? static_cast<uint32_t>(periodFrames)
                                      : std::max<uint32_t>(1, static_cast<uint32_t>((static_cast<uint64_t>(periodFrames) * 44100ULL + hwRate - 1) / hwRate));
                mixBuffer.resize(static_cast<std::size_t>(mixFrames) * 2, 0.0f);

                while (running) {
                    if (callback) {
                        callback(mixBuffer.data(), mixFrames, callbackUserData);
                    } else {
                        std::fill(mixBuffer.begin(), mixBuffer.end(), 0.0f);
                    }

                    const float *outData = mixBuffer.data();
                    snd_pcm_uframes_t toWrite = mixFrames;
                    if (hwRate != 44100) {
                        Resample(mixBuffer, resampleBuffer, 2, 2, 44100, hwRate);
                        outData = resampleBuffer.data();
                        toWrite = static_cast<snd_pcm_uframes_t>(resampleBuffer.size() / 2);
                    }

                    snd_pcm_sframes_t written = 0;
                    while (toWrite > 0 && running) {
                        snd_pcm_sframes_t ret = snd_pcm_writei(handle, outData + written * 2, toWrite);
                        if (ret == -EAGAIN) {
                            continue;
                        }
                        if (ret == -EPIPE) {
                            snd_pcm_prepare(handle);
                            continue;
                        }
                        if (ret < 0) {
                            break;
                        }
                        written += ret;
                        toWrite -= static_cast<snd_pcm_uframes_t>(ret);
                    }
                }
            }
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<AlsaBackend>();
        }

#elif defined(_WIN32)

        class WasapiBackend : public OutputBackend {
          public:
            WasapiBackend() = default;

            ~WasapiBackend() override {
                Shutdown();
            }

            bool Initialize() override {
                if (initialized)
                    return true;

                HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                if (FAILED(hr) && hr != RPC_E_CHANGED_MODE && hr != S_FALSE) {
                    return false;
                }

                hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **)&enumerator);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&audioClient);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                WAVEFORMATEX *pwfx = nullptr;
                hr = audioClient->GetMixFormat(&pwfx);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                WAVEFORMATEXTENSIBLE wfxExt{};
                wfxExt.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
                wfxExt.Format.nChannels = 2;
                wfxExt.Format.nSamplesPerSec = 44100;
                wfxExt.Format.wBitsPerSample = 32;
                wfxExt.Format.nBlockAlign = (wfxExt.Format.nChannels * wfxExt.Format.wBitsPerSample) / 8;
                wfxExt.Format.nAvgBytesPerSec = wfxExt.Format.nSamplesPerSec * wfxExt.Format.nBlockAlign;
                wfxExt.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
                wfxExt.Samples.wValidBitsPerSample = 32;
                wfxExt.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
                wfxExt.SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT_QBX;

                DWORD flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

                // Try Win10+ auto-convert first using our ideal 44100Hz float format
                hr = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, flags, 0, 0, &wfxExt.Format, nullptr);

                if (FAILED(hr)) {
                    // Fallback for older Windows: we must use the mix format exactly.
                    mixSampleRate = pwfx->nSamplesPerSec;
                    hr = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, pwfx, nullptr);
                    if (FAILED(hr)) {
                        CoTaskMemFree(pwfx);
                        Shutdown();
                        return false;
                    }
                } else {
                    mixSampleRate = 44100;
                }

                isFloat = false;
                if (mixSampleRate == 44100) {
                    isFloat = true; // We successfully used wfxExt
                } else {
                    if (pwfx->wFormatTag == WAVE_FORMAT_IEEE_FLOAT)
                        isFloat = true;
                    else if (pwfx->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
                        WAVEFORMATEXTENSIBLE *pEx = reinterpret_cast<WAVEFORMATEXTENSIBLE *>(pwfx);
                        if (pEx->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT_QBX)
                            isFloat = true;
                    }
                }

                CoTaskMemFree(pwfx);

                eventHandle = CreateEventA(nullptr, FALSE, FALSE, nullptr);
                if (!eventHandle) {
                    Shutdown();
                    return false;
                }

                hr = audioClient->SetEventHandle(eventHandle);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                hr = audioClient->GetService(__uuidof(IAudioRenderClient), (void **)&renderClient);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                hr = audioClient->GetBufferSize(&bufferSizeFrames);
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                hr = audioClient->Start();
                if (FAILED(hr)) {
                    Shutdown();
                    return false;
                }

                running = true;
                thread = std::thread(&WasapiBackend::ThreadLoop, this);

                initialized = true;
                return true;
            }

            void Shutdown() override {
                running = false;
                if (eventHandle) {
                    SetEvent(eventHandle);
                }
                if (thread.joinable()) {
                    thread.join();
                }

                if (audioClient) {
                    audioClient->Stop();
                }

                if (renderClient) {
                    renderClient->Release();
                    renderClient = nullptr;
                }
                if (audioClient) {
                    audioClient->Release();
                    audioClient = nullptr;
                }
                if (device) {
                    device->Release();
                    device = nullptr;
                }
                if (enumerator) {
                    enumerator->Release();
                    enumerator = nullptr;
                }
                if (eventHandle) {
                    CloseHandle(eventHandle);
                    eventHandle = nullptr;
                }

                initialized = false;
            }

            bool IsReady() const override {
                return initialized;
            }

            uint32_t SampleRate() const override {
                return 44100;
            }

            void SetCallback(RenderCallback cb, void *userData) override {
                callback = cb;
                callbackUserData = userData;
            }

          private:
            IMMDeviceEnumerator *enumerator = nullptr;
            IMMDevice *device = nullptr;
            IAudioClient *audioClient = nullptr;
            IAudioRenderClient *renderClient = nullptr;
            HANDLE eventHandle = nullptr;
            UINT32 bufferSizeFrames = 0;
            uint32_t mixSampleRate = 44100;
            bool isFloat = true;

            std::atomic<bool> initialized{false};
            std::atomic<bool> running{false};
            std::thread thread;

            RenderCallback callback = nullptr;
            void *callbackUserData = nullptr;

            void ThreadLoop() {
                std::vector<float> mixBuffer;
                std::vector<float> resampleBuffer;

                while (running) {
                    DWORD waitRes = WaitForSingleObject(eventHandle, 2000);
                    if (waitRes != WAIT_OBJECT_0) {
                        if (!running)
                            break;
                        continue;
                    }
                    if (!running)
                        break;

                    UINT32 padding = 0;
                    if (FAILED(audioClient->GetCurrentPadding(&padding)))
                        break;

                    UINT32 availableFrames = bufferSizeFrames - padding;
                    if (availableFrames == 0)
                        continue;

                    BYTE *pData = nullptr;
                    if (FAILED(renderClient->GetBuffer(availableFrames, &pData)))
                        break;

                    uint32_t qbxFrames = availableFrames;
                    if (mixSampleRate != 44100) {
                        qbxFrames = static_cast<uint32_t>(static_cast<uint64_t>(availableFrames) * 44100 / mixSampleRate);
                        if (qbxFrames == 0)
                            qbxFrames = 1;
                    }

                    mixBuffer.resize(qbxFrames * 2, 0.0f);
                    if (callback) {
                        callback(mixBuffer.data(), qbxFrames, callbackUserData);
                    } else {
                        std::fill(mixBuffer.begin(), mixBuffer.end(), 0.0f);
                    }

                    if (mixSampleRate != 44100) {
                        resampleBuffer.resize(availableFrames * 2, 0.0f);
                        Resample(mixBuffer, resampleBuffer, 2, 2, 44100, mixSampleRate);
                    }

                    const float *outFloats = (mixSampleRate == 44100) ? mixBuffer.data() : resampleBuffer.data();

                    if (isFloat) {
                        std::memcpy(pData, outFloats, availableFrames * 2 * sizeof(float));
                    } else {
                        int16_t *pOut = reinterpret_cast<int16_t *>(pData);
                        for (UINT32 i = 0; i < availableFrames * 2; ++i) {
                            float s = outFloats[i];
                            if (s > 1.0f)
                                s = 1.0f;
                            if (s < -1.0f)
                                s = -1.0f;
                            pOut[i] = static_cast<int16_t>(s * 32767.0f);
                        }
                    }

                    renderClient->ReleaseBuffer(availableFrames, 0);
                }
            }
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<WasapiBackend>();
        }

#elif defined(__APPLE__)

        class AudioQueueBackend : public OutputBackend {
          public:
            AudioQueueBackend() = default;

            ~AudioQueueBackend() override {
                Shutdown();
            }

            bool Initialize() override {
                if (queue) {
                    return true;
                }

                AudioStreamBasicDescription format{};
                format.mSampleRate = 44100.0;
                format.mFormatID = kAudioFormatLinearPCM;
                format.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagsNativeEndian;
                format.mBytesPerPacket = 8;
                format.mFramesPerPacket = 1;
                format.mBytesPerFrame = 8;
                format.mChannelsPerFrame = 2;
                format.mBitsPerChannel = 32;

                OSStatus status = AudioQueueNewOutput(&format, AudioQueueOutputCallback, this, nullptr, nullptr, 0, &queue);
                if (status != noErr) {
                    return false;
                }

                actualSampleRate = 44100;
                periodFrames = 1024;
                const UInt32 bufferSize = periodFrames * 2 * sizeof(float);

                for (std::size_t i = 0; i < buffers.size(); ++i) {
                    AudioQueueBufferRef buffer = nullptr;
                    status = AudioQueueAllocateBuffer(queue, bufferSize, &buffer);
                    if (status != noErr) {
                        AudioQueueDispose(queue, true);
                        queue = nullptr;
                        return false;
                    }
                    buffer->mAudioDataByteSize = 0;
                    buffers[i] = buffer;
                }

                // Prime the queue with silence to get the callback running.
                for (auto *buffer : buffers) {
                    buffer->mAudioDataByteSize = periodFrames * 2 * sizeof(float);
                    std::memset(buffer->mAudioData, 0, buffer->mAudioDataByteSize);
                    AudioQueueEnqueueBuffer(queue, buffer, 0, nullptr);
                }

                status = AudioQueueStart(queue, nullptr);
                if (status != noErr) {
                    AudioQueueDispose(queue, true);
                    queue = nullptr;
                    return false;
                }

                initialized = true;
                return true;
            }

            void Shutdown() override {
                if (queue) {
                    AudioQueueStop(queue, true);
                    AudioQueueDispose(queue, true);
                    queue = nullptr;
                }
                initialized = false;
            }

            bool IsReady() const override {
                return initialized;
            }

            uint32_t SampleRate() const override {
                return actualSampleRate;
            }

            void SetCallback(RenderCallback cb, void *userData) override {
                callback = cb;
                callbackUserData = userData;
            }

          private:
            AudioQueueRef queue = nullptr;
            bool initialized = false;
            uint32_t actualSampleRate = 44100;
            uint32_t periodFrames = 1024;
            std::array<AudioQueueBufferRef, 3> buffers{};

            RenderCallback callback = nullptr;
            void *callbackUserData = nullptr;

            static void AudioQueueOutputCallback(void *userData, AudioQueueRef, AudioQueueBufferRef buffer) {
                auto *self = static_cast<AudioQueueBackend *>(userData);
                const UInt32 wantedBytes = self->periodFrames * 2 * sizeof(float);
                if (buffer->mAudioDataBytesCapacity < wantedBytes) {
                    buffer->mAudioDataByteSize = buffer->mAudioDataBytesCapacity;
                } else {
                    buffer->mAudioDataByteSize = wantedBytes;
                }

                if (self->callback) {
                    self->callback(static_cast<float *>(buffer->mAudioData), self->periodFrames, self->callbackUserData);
                } else {
                    std::memset(buffer->mAudioData, 0, buffer->mAudioDataByteSize);
                }

                AudioQueueEnqueueBuffer(self->queue, buffer, 0, nullptr);
            }
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<AudioQueueBackend>();
        }

#else

        class NullBackend : public OutputBackend {
          public:
            bool Initialize() override {
                return false;
            }

            void Shutdown() override {}

            bool IsReady() const override {
                return false;
            }

            uint32_t SampleRate() const override {
                return 44100;
            }

            void SetCallback(RenderCallback, void *) override {}
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<NullBackend>();
        }

#endif

    } // namespace Audio
} // namespace QBX
