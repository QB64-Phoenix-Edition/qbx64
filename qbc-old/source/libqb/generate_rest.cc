/**
 * generate_rest.cc - Generate a rest (silence) for specified duration
 */

#include "libqb.h"

/* External helper functions */
extern bool ring_push(int16_t sample);
extern bool channel_push(int channel, int16_t sample);

/* Generate a rest (silence) for specified duration */
void QB_GenerateRest(int duration_ms) {
    QB_GenerateRestChannel(duration_ms, -1); /* Default to main buffer */
}

/* Generate a rest on a specific channel (for 3-channel mixing) */
void QB_GenerateRestChannel(int duration_ms, int channel) {
    if (duration_ms <= 0) {
        return;
    }

    /* Calculate number of samples */
    int samples = (SAMPLE_RATE * duration_ms) / 1000;
    if (samples <= 0) {
        return;
    }

    /* Push silence samples to ring buffer */
    for (int i = 0; i < samples; i++) {
        if (channel >= 0 && channel <= 2) {
            channel_push(channel, (int16_t)0);
        } else {
            ring_push((int16_t)0);
        }
    }
}
