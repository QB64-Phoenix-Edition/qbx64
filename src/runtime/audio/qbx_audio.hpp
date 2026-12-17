#pragma once

#include "../qbx.hpp"
#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"
#include <cstdint>

namespace QBX {
    namespace Audio {

        int64_t Open(const DString &source, const DString &mode = DString());
        int64_t Copy(int64_t handle);
        double Len(int64_t handle);
        double GetPos(int64_t handle);
        int64_t New(int64_t frames, int32_t channels, int32_t bits, int64_t sampleRate);
        type_mem_block MemSound(int64_t handle, int32_t targetChannel);
        void Close(int64_t handle);
        void LoadMidiSoundBank(const DString &bank, const DString &options = DString());

        int64_t OpenRaw();
        int64_t Rate();

        void Play(int64_t handle);
        void Loop(int64_t handle);
        void Stop(int64_t handle);
        void Pause(int64_t handle);
        QBBool IsPlaying(int64_t handle);
        QBBool IsPaused(int64_t handle);
        void SetPos(int64_t handle, double seconds);
        void SetLimit(int64_t handle, double seconds);
        void SetVolume(int64_t handle, float volume);
        void SetBalance(int64_t handle, float x, float y, float z, int32_t channel);
        void PlayCopy(int64_t handle, float volume, float x, float y, float z);
        void PlayFile(const DString &fileName, int32_t sync, float volume);

        double RawLen(int64_t handle);
        void Raw(float left, float right, int64_t handle);
        void RawBatch(const void *data, int32_t channels, int64_t handle, int64_t frames);
        void RawDone(int64_t handle);

        void Sound(float frequency, float duration, float volume = -1.0f, float pan = std::numeric_limits<float>::quiet_NaN(), int32_t waveform = -1,
                   float waveformParam = -1.0f, int32_t voice = -1);
        void SetSoundWait(bool wait);

        void Play(const DString &mml1, const DString &mml2 = DString(), const DString &mml3 = DString(), const DString &mml4 = DString());
        double PlayRemaining(int32_t voice);

        void Wave(int32_t voice, const void *data, int64_t frames);
        void WaveBlock(int32_t voice, const type_mem_block &block, int64_t frames = 0);

        void Update();

    } // namespace Audio
} // namespace QBX
