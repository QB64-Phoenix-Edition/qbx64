/**
 * init_sound.cc - Initialize sound system
 */

#include "libqb.h"
#include <cstdio>

/* External sound globals */
extern AudioStream audio_stream;
extern bool audio_device_open;

/* Initialize sound system */
int QB_InitSound(void) {
    /* Initialize audio device with raylib */
    InitAudioDevice();
    audio_device_open = true;

    /* Create an audio stream for playback (44100 Hz, 16-bit, stereo) */
    audio_stream = LoadAudioStream(44100, 16, 2);
    if (!IsAudioStreamValid(audio_stream)) {
        /* If LoadAudioStream fails, just fall back without audio */
        CloseAudioDevice();
        audio_device_open = false;
        fprintf(stderr, "Warning: Could not open audio stream, audio disabled\n");
        return -1;
    }

    /* Set default buffer size */
    SetAudioStreamBufferSizeDefault(4096);

    return 0;
}
