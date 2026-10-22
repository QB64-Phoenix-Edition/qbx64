/**
 * note_to_frequency.cc - Convert note and octave to frequency in Hz
 */

#include "libqb.h"
#include <cmath>

/* Standard musical frequencies (A4 = 440 Hz) */
/* Notes: C, C#, D, D#, E, F, F#, G, G#, A, A#, B */
static const double note_frequencies[12] = {
    261.63, /* C */
    277.18, /* C# */
    293.66, /* D */
    311.13, /* D# */
    329.63, /* E */
    349.23, /* F */
    369.99, /* F# */
    392.00, /* G */
    415.30, /* G# */
    440.00, /* A */
    466.16, /* A# */
    493.88  /* B */
};

/* Convert note and octave to frequency in Hz */
int QB_NoteToFrequency(int note, int octave) {
    if (note < 0 || note > 11 || octave < 0 || octave > 6) {
        return 0;
    }

    /* Calculate frequency based on octave */
    /* Each octave doubles the frequency */
    double base_freq = note_frequencies[note];
    double octave_multiplier = pow(2.0, octave - 4);

    return (int)(base_freq * octave_multiplier);
}
