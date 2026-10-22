/**
 * sound.cc - Play a simple tone
 */

#include "libqb.h"

/* External sound globals */
extern AudioStream audio_stream;
extern bool audio_device_open;
extern bool audio_playing;
extern int audio_buf_count;

/* External helper functions */
extern void QB_GenerateTone(int frequency, int duration_ms, int volume);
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

/* Play a simple tone */
void QB_Sound(int frequency, int duration, int volume) {
    if (!audio_device_open || !g_rt.sound_enabled) {
        return;
    }

    /* Check speaker switches - SOUND statement uses external speaker */
    if (!sound_on) {
        return;
    }

    /* Validate volume */
    if (volume < 0 || volume > 15) {
        volume = 15;
    }

    /* Convert duration from clock ticks to milliseconds (approximate) */
    int duration_ms = (duration * 1000) / 18;
    if (duration_ms <= 0)
        duration_ms = 100;

    /* Generate tone into ring buffer */
    QB_GenerateTone(frequency, duration_ms, volume);

    /* Play the buffered audio */
    double duration_sec = (double)audio_buf_count / SAMPLE_RATE;
    int sleep_ms = (int)(duration_sec * 1000.0);
    if (sleep_ms < 50)
        sleep_ms = 50;

    /* Feed samples to audio stream */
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
