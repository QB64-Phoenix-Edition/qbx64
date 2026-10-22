/**
 * generate_tone.cc - Generate a tone with specified frequency, duration, and volume
 */

#include "libqb.h"
#include <cmath>

/* External helper functions */
extern bool ring_push(int16_t sample);
extern bool channel_push(int channel, int16_t sample);

/* Generate a tone with specified frequency, duration, and volume */
void QB_GenerateTone(int frequency, int duration_ms, int volume) {
    QB_GenerateToneChannel(frequency, duration_ms, volume, -1); /* Default to main buffer */
}

/* Generate a tone on a specific channel (for 3-channel mixing) */
void QB_GenerateToneChannel(int frequency, int duration_ms, int volume, int channel) {
    if (frequency <= 0 || duration_ms <= 0) {
        return;
    }

    /* Calculate number of samples */
    int samples = (SAMPLE_RATE * duration_ms) / 1000;
    if (samples <= 0) {
        return;
    }

    /* Generate sine wave (smoother than square wave) */
    double amplitude = (volume / 15.0) * 16384.0; /* Scale volume */
    double phase = 0.0;
    double phase_increment = (2.0 * M_PI * frequency) / SAMPLE_RATE;

    for (int i = 0; i < samples; i++) {
        int16_t sample = (int16_t)(amplitude * sin(phase));
        if (channel >= 0 && channel <= 2) {
            channel_push(channel, sample);
        } else {
            ring_push(sample);
        }
        phase += phase_increment;
        if (phase >= 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }
    }
}
