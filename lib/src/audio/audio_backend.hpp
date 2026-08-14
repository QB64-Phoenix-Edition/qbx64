#pragma once

#include <cstdint>
#include <memory>

namespace QBX {
    namespace Audio {

        // Render callback: fill 'frames' stereo float frames (2 * frames values).
        using RenderCallback = void (*)(float *buffer, uint32_t frames, void *userData);

        class OutputBackend {
          public:
            virtual ~OutputBackend() = default;

            // Open the OS audio device. Returns true if the device is ready.
            virtual bool Initialize() = 0;

            // Stop playback and release the device.
            virtual void Shutdown() = 0;

            // Whether Initialize() succeeded.
            virtual bool IsReady() const = 0;

            // Playback sample rate (Hz). Valid after Initialize() succeeds.
            virtual uint32_t SampleRate() const = 0;

            // Set the callback that produces the next chunk of audio.
            virtual void SetCallback(RenderCallback callback, void *userData) = 0;
        };

        // Factory: returns a platform-specific backend (or a no-op backend if the
        // platform is not supported / the OS headers are unavailable).
        std::unique_ptr<OutputBackend> CreateOutputBackend();

    } // namespace Audio
} // namespace QBX
