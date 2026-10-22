/**
 * shutdown_sound.cc - Shutdown sound system
 */

#include "libqb.h"

/* External sound globals */
extern AudioStream audio_stream;
extern bool audio_device_open;
extern bool audio_playing;

/* External helper functions */
extern void ring_clear(void);

/* Shutdown sound system */
void QB_ShutdownSound(void) {
    if (audio_device_open) {
        if (audio_playing) {
            StopAudioStream(audio_stream);
            audio_playing = false;
        }
        UnloadAudioStream(audio_stream);
        CloseAudioDevice();
        audio_device_open = false;
    }
    ring_clear();
}
