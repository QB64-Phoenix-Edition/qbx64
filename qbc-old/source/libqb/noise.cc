/**
 * noise.cc - NOISE statement (Tandy/PCjr)
 */

#include "libqb.h"
#include <cmath>

/* External sound globals */
#define SAMPLE_RATE 44100
extern AudioStream audio_stream;
extern bool audio_device_open;
extern bool audio_playing;
extern int audio_buf_count;

/* External helper functions */
extern bool ring_push(int16_t sample);
extern int ring_drain(int16_t *buf, int max_count);
extern void ring_clear(void);

/* External speaker switches */
extern bool beep_on;
extern bool sound_on;

/* Cross-platform sleep */
#ifdef _WIN32
#    define Rectangle Win32Rectangle
#    define CloseWindow Win32CloseWindow
#    define ShowCursor Win32ShowCursor
#    include <windows.h>
#    undef Rectangle
#    undef CloseWindow
#    undef ShowCursor
#    define qb_sleep_ms(ms) Sleep(ms)
#else
#    include <unistd.h>
#    define qb_sleep_ms(ms) usleep((ms) * 1000)
#endif

/* NOISE statement - generate noise through Tandy 3 Voice/PCjr 3 Voice */
void QB_Noise(int source, int volume, int duration) {
    if (!audio_device_open || !g_rt.sound_enabled) {
        return;
    }

    /* Check speaker switches - NOISE goes to external speaker (SOUND) */
    if (!sound_on) {
        return;
    }

    if (source < 0 || source > 7 || volume < 0 || volume > 15 || duration <= 0) {
        return;
    }

    /* Convert duration from clock ticks to milliseconds (18.2 ticks per second) */
    int duration_ms = (duration * 1000) / 18;
    if (duration_ms <= 0) {
        return;
    }

    /* Generate noise samples */
    int samples = (SAMPLE_RATE * duration_ms) / 1000;
    if (samples <= 0) {
        return;
    }

    double amplitude = (volume / 15.0) * 16384.0;
    for (int i = 0; i < samples; i++) {
        /* Generate pseudo-random noise */
        /* Note: This is a simplification - Tandy/PCjr used actual noise generator frequencies */
        int16_t sample = (int16_t)((rand() % 32768 - 16384) * (amplitude / 16384.0));
        ring_push(sample);
    }

    /* Play the noise */
    double duration_sec = (double)audio_buf_count / SAMPLE_RATE;
    int sleep_ms = (int)(duration_sec * 1000.0);
    if (sleep_ms < 50)
        sleep_ms = 50;

    bool done = false;
    while (!done) {
        int16_t feed_buf[2048];
        int to_feed = audio_buf_count;
        if (to_feed > 2048)
            to_feed = 2048;

        if (to_feed > 0) {
            int drained = ring_drain(feed_buf, to_feed);
            if (drained > 0) {
                UpdateAudioStream(audio_stream, feed_buf, drained);
            }
        }

        if (!audio_playing) {
            PlayAudioStream(audio_stream);
            audio_playing = true;
        }

        if (audio_buf_count <= 2048)
            done = true;
        qb_sleep_ms(1);
    }

    qb_sleep_ms(sleep_ms);
    StopAudioStream(audio_stream);
    audio_playing = false;
    ring_clear();
}
