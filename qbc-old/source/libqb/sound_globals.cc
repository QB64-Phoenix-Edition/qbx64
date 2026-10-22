/**
 * sound_globals.cc - Static sound variables and helper functions
 */

#include "libqb.h"

/* Circular audio buffer for synchronous playback */
#define AUDIO_BUF_SIZE (SAMPLE_RATE * 4) /* 4 seconds at 44100 Hz */
int16_t audio_ring_buf[AUDIO_BUF_SIZE];
int audio_buf_head = 0;
int audio_buf_tail = 0;
int audio_buf_count = 0;
bool audio_playing = false;
AudioStream audio_stream = {};
bool audio_device_open = false;

/* 3-channel ring buffers for Tandy/PCjr */
#define CHANNEL_BUF_SIZE (SAMPLE_RATE * 2) /* 2 seconds per channel */
int16_t channel_buf[3][CHANNEL_BUF_SIZE];
int channel_head[3] = {0, 0, 0};
int channel_tail[3] = {0, 0, 0};
int channel_count[3] = {0, 0, 0};
bool channel_active[3] = {false, false, false};

/* Per-channel PLAY states for Tandy/PCjr 3-voice */
QB_PlayState play_state[3];

/* Circular buffer push (returns false if full) */
bool ring_push(int16_t sample) {
    if (audio_buf_count >= AUDIO_BUF_SIZE)
        return false;
    audio_ring_buf[audio_buf_head] = sample;
    audio_buf_head = (audio_buf_head + 1) % AUDIO_BUF_SIZE;
    audio_buf_count++;
    return true;
}

/* Circular buffer drain (returns number of samples drained) */
int ring_drain(int16_t *buf, int max_count) {
    int count = audio_buf_count < max_count ? audio_buf_count : max_count;
    for (int i = 0; i < count; i++) {
        buf[i] = audio_ring_buf[audio_buf_tail];
        audio_buf_tail = (audio_buf_tail + 1) % AUDIO_BUF_SIZE;
    }
    audio_buf_count -= count;
    return count;
}

/* Clear the ring buffer */
void ring_clear(void) {
    audio_buf_head = 0;
    audio_buf_tail = 0;
    audio_buf_count = 0;
}

/* Channel buffer push (for 3-channel mixing) */
bool channel_push(int channel, int16_t sample) {
    if (channel < 0 || channel > 2)
        return false;
    if (channel_count[channel] >= CHANNEL_BUF_SIZE)
        return false;
    channel_buf[channel][channel_head[channel]] = sample;
    channel_head[channel] = (channel_head[channel] + 1) % CHANNEL_BUF_SIZE;
    channel_count[channel]++;
    channel_active[channel] = true;
    return true;
}

/* Mix channels into main buffer */
void mix_channels(void) {
    /* Find the maximum channel count */
    int max_count = 0;
    for (int i = 0; i < 3; i++) {
        if (channel_count[i] > max_count)
            max_count = channel_count[i];
    }

    /* Mix samples by adding them together */
    for (int i = 0; i < max_count; i++) {
        int32_t mixed = 0;
        for (int ch = 0; ch < 3; ch++) {
            if (i < channel_count[ch]) {
                mixed += channel_buf[ch][channel_tail[ch]];
                channel_tail[ch] = (channel_tail[ch] + 1) % CHANNEL_BUF_SIZE;
                channel_count[ch]--;
            }
        }
        /* Clamp to prevent overflow */
        if (mixed > 32767) mixed = 32767;
        if (mixed < -32768) mixed = -32768;
        ring_push((int16_t)mixed);
    }

    /* Reset channel states */
    for (int i = 0; i < 3; i++) {
        channel_count[i] = 0;
        channel_active[i] = false;
    }
}

/* Clear channel buffers */
void channel_clear(void) {
    for (int i = 0; i < 3; i++) {
        channel_head[i] = 0;
        channel_tail[i] = 0;
        channel_count[i] = 0;
        channel_active[i] = false;
    }
}
