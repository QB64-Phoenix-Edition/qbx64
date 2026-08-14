#include "audio_backend.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <alsa/asoundlib.h>
#elif defined(_WIN32)
#include <windows.h>
#include <mmsystem.h>
#elif defined(__APPLE__)
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#endif

namespace QBX {
    namespace Audio {

#if defined(__linux__)

        class AlsaBackend : public OutputBackend {
          public:
            AlsaBackend() = default;
            ~AlsaBackend() override { Shutdown(); }

            bool Initialize() override {
                if (handle) {
                    return true;
                }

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

                uint32_t rate = 44100;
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

                actualSampleRate = rate;

                err = snd_pcm_prepare(handle);
                if (err < 0) {
                    snd_pcm_close(handle);
                    handle = nullptr;
                    return false;
                }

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

            bool IsReady() const override { return handle != nullptr; }
            uint32_t SampleRate() const override { return actualSampleRate; }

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
                std::vector<float> buffer(periodFrames * 2, 0.0f);
                while (running) {
                    if (callback) {
                        callback(buffer.data(), static_cast<uint32_t>(periodFrames), callbackUserData);
                    } else {
                        std::fill(buffer.begin(), buffer.end(), 0.0f);
                    }

                    snd_pcm_sframes_t written = 0;
                    snd_pcm_uframes_t toWrite = periodFrames;
                    while (toWrite > 0 && running) {
                        snd_pcm_sframes_t ret = snd_pcm_writei(handle, buffer.data() + written * 2, toWrite);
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

        class WaveOutBackend : public OutputBackend {
          public:
            WaveOutBackend() = default;
            ~WaveOutBackend() override { Shutdown(); }

            bool Initialize() override {
                if (initialized) {
                    return true;
                }

                WAVEFORMATEX wfx{};
                wfx.wFormatTag = WAVE_FORMAT_PCM;
                wfx.nChannels = 2;
                wfx.nSamplesPerSec = 44100;
                wfx.wBitsPerSample = 16;
                wfx.nBlockAlign = static_cast<WORD>(wfx.nChannels * wfx.wBitsPerSample / 8);
                wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

                MMRESULT res = waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);
                if (res != MMSYSERR_NOERROR) {
                    return false;
                }

                actualSampleRate = 44100;
                periodFrames = 1024;
                const std::size_t bufferSize = periodFrames * 2 * sizeof(int16_t);

                for (auto &slot : buffers) {
                    slot.data.resize(periodFrames * 2, 0);
                    slot.header.lpData = reinterpret_cast<LPSTR>(slot.data.data());
                    slot.header.dwBufferLength = static_cast<DWORD>(bufferSize);
                    slot.header.dwFlags = 0;
                    waveOutPrepareHeader(hWaveOut, &slot.header, sizeof(WAVEHDR));
                }

                running = true;
                thread = std::thread(&WaveOutBackend::ThreadLoop, this);
                initialized = true;
                return true;
            }

            void Shutdown() override {
                running = false;
                if (thread.joinable()) {
                    thread.join();
                }
                if (hWaveOut) {
                    waveOutReset(hWaveOut);
                    for (auto &slot : buffers) {
                        if (!(slot.header.dwFlags & WHDR_PREPARED)) {
                            while ((slot.header.dwFlags & WHDR_DONE) == 0) {
                                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                            }
                        }
                        waveOutUnprepareHeader(hWaveOut, &slot.header, sizeof(WAVEHDR));
                    }
                    waveOutClose(hWaveOut);
                    hWaveOut = nullptr;
                }
                initialized = false;
            }

            bool IsReady() const override { return initialized; }
            uint32_t SampleRate() const override { return actualSampleRate; }

            void SetCallback(RenderCallback cb, void *userData) override {
                callback = cb;
                callbackUserData = userData;
            }

          private:
            HWAVEOUT hWaveOut = nullptr;
            std::atomic<bool> initialized{false};
            std::atomic<bool> running{false};
            std::thread thread;
            uint32_t actualSampleRate = 44100;
            uint32_t periodFrames = 1024;

            RenderCallback callback = nullptr;
            void *callbackUserData = nullptr;

            struct BufferSlot {
                std::vector<int16_t> data;
                WAVEHDR header{};
            };
            std::array<BufferSlot, 2> buffers{};

            void ThreadLoop() {
                std::vector<float> floatBuffer(periodFrames * 2, 0.0f);
                std::size_t current = 0;
                while (running) {
                    BufferSlot &slot = buffers[current];

                    // Wait for the previous use of this slot to finish.
                    if ((slot.header.dwFlags & WHDR_INQUEUE) != 0) {
                        while ((slot.header.dwFlags & WHDR_DONE) == 0 && running) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(1));
                        }
                    }

                    if (!running) {
                        break;
                    }

                    if (callback) {
                        callback(floatBuffer.data(), periodFrames, callbackUserData);
                    } else {
                        std::fill(floatBuffer.begin(), floatBuffer.end(), 0.0f);
                    }

                    // Float to int16 conversion with clipping.
                    for (std::size_t i = 0; i < slot.data.size(); ++i) {
                        float sample = floatBuffer[i];
                        if (sample > 1.0f) sample = 1.0f;
                        if (sample < -1.0f) sample = -1.0f;
                        slot.data[i] = static_cast<int16_t>(sample * 32767.0f);
                    }

                    slot.header.dwFlags &= ~WHDR_DONE;
                    waveOutWrite(hWaveOut, &slot.header, sizeof(WAVEHDR));
                    current = (current + 1) % buffers.size();
                }
            }
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<WaveOutBackend>();
        }

#elif defined(__APPLE__)

        class AudioQueueBackend : public OutputBackend {
          public:
            AudioQueueBackend() = default;
            ~AudioQueueBackend() override { Shutdown(); }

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

            bool IsReady() const override { return initialized; }
            uint32_t SampleRate() const override { return actualSampleRate; }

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
            bool Initialize() override { return false; }
            void Shutdown() override {}
            bool IsReady() const override { return false; }
            uint32_t SampleRate() const override { return 44100; }
            void SetCallback(RenderCallback, void *) override {}
        };

        std::unique_ptr<OutputBackend> CreateOutputBackend() {
            return std::make_unique<NullBackend>();
        }

#endif

    } // namespace Audio
} // namespace QBX
