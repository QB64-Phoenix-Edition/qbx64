/**
 * play_multi.cc - PLAY multi-string (Tandy/PCjr 3-voice)
 */

#include "libqb.h"

/* External helper functions */
extern void QB_PlayChannel(const char *notes, int channel);
extern void mix_channels(void);
extern void channel_clear(void);

/* External audio globals */
extern AudioStream audio_stream;
extern bool audio_device_open;
extern bool audio_playing;
extern int audio_buf_count;

/* External speaker switches */
extern bool sound_on;

/* External helper functions */
extern int ring_drain(int16_t *buf, int max_count);
extern void ring_clear(void);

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

/* PLAY multi-string (Tandy/PCjr 3-voice) */
/* Each string is played on a different voice (0, 1, 2) simultaneously */
void QB_PlayMulti(const char *notes1, const char *notes2, const char *notes3) {
    if (!audio_device_open || !g_rt.sound_enabled) {
        return;
    }

    /* Check speaker switches - PLAY uses external speaker */
    if (!sound_on) {
        return;
    }

    /* Clear channel buffers */
    channel_clear();

    /* Parse and generate each string to its respective channel */
    if (notes1 && notes1[0]) {
        QB_PlayChannel(notes1, 0);
    }
    if (notes2 && notes2[0]) {
        QB_PlayChannel(notes2, 1);
    }
    if (notes3 && notes3[0]) {
        QB_PlayChannel(notes3, 2);
    }

    /* Mix channels into main buffer */
    mix_channels();

    /* Play the mixed audio */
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
    channel_clear();
}
