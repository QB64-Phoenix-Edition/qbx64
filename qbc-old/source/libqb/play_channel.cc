/**
 * play_channel.cc - PLAY with channel support (Tandy/PCjr 3-voice)
 */

#include "libqb.h"
#include <ctype.h>
#include <stdio.h>

/* External helper functions */
extern void QB_GenerateToneChannel(int frequency, int duration_ms, int volume, int channel);
extern void QB_GenerateRestChannel(int duration_ms, int channel);
extern int QB_NoteToFrequency(int note, int octave);
extern int QB_InitializePlayState(QB_PlayState *state);

/* External per-channel PLAY states */
extern QB_PlayState play_state[3];

/* PLAY with channel support - parses PLAY string and generates tones on specified channel */
void QB_PlayChannel(const char *notes, int channel) {
    if (!notes || !notes[0]) {
        return;
    }

    /* Validate channel */
    if (channel < 0 || channel > 2) {
        return;
    }

    /* Initialize this channel's PLAY state only if not already initialized */
    if (play_state[channel].tempo == 0) {
        QB_InitializePlayState(&play_state[channel]);
    }
    play_state[channel].voice = channel;

    /* Parse PLAY string with correct note mapping (chromatic scale) */
    /* C=0, C#=1, D=2, D#=3, E=4, F=5, F#=6, G=7, G#=8, A=9, A#=10, B=11 */
    const char *p = notes;
    while (*p) {
        /* Skip whitespace */
        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        }

        /* Convert to uppercase for case-insensitive parsing */
        char ch = toupper((unsigned char)*p);
        char mcmd; /* For M command */
        
        int current_note = -1;
        int sharp = 0; /* # or + sharp */
        int flat = 0;  /* - flat */
        int dotted = 0; /* dotted note */
        int explicit_duration = 0; /* explicit duration on note */
        
        /* Parse note letter */
        switch (ch) {
            case 'A': current_note = 9; break;
            case 'B': current_note = 11; break;
            case 'C': current_note = 0; break;
            case 'D': current_note = 2; break;
            case 'E': current_note = 4; break;
            case 'F': current_note = 5; break;
            case 'G': current_note = 7; break;
            case 'O': /* Octave command */
                p++;
                if (*p >= '0' && *p <= '6') {
                    play_state[channel].octave = *p - '0';
                } else if (*p == 'N' || *p == 'n') { /* On - next octave */
                    if (play_state[channel].octave < 6) {
                        play_state[channel].octave++;
                    }
                    p++;
                } else {
                    fprintf(stderr, "PLAY error: Invalid octave specification\n");
                    p--; /* No valid digit, back up */
                }
                continue;
            case 'L': /* Length command */
                p++;
                if (*p >= '0' && *p <= '9') {
                    int len = 0;
                    while (*p >= '0' && *p <= '9') {
                        len = len * 10 + (*p - '0');
                        p++;
                    }
                    if (len >= 1 && len <= 64) {
                        play_state[channel].duration = len;
                    } else {
                        fprintf(stderr, "PLAY error: Invalid length %d (must be 1-64)\n", len);
                    }
                    p--; /* Back up for loop increment */
                } else {
                    fprintf(stderr, "PLAY error: Invalid length specification\n");
                    p--; /* No digit, back up */
                }
                continue;
            case 'T': /* Tempo command */
                p++;
                if (*p >= '0' && *p <= '9') {
                    int tempo = 0;
                    while (*p >= '0' && *p <= '9') {
                        tempo = tempo * 10 + (*p - '0');
                        p++;
                    }
                    if (tempo >= 32 && tempo <= 255) {
                        play_state[channel].tempo = tempo;
                    } else {
                        fprintf(stderr, "PLAY error: Invalid tempo %d (must be 32-255)\n", tempo);
                    }
                    p--; /* Back up for loop increment */
                } else {
                    fprintf(stderr, "PLAY error: Invalid tempo specification\n");
                    p--; /* No digit, back up */
                }
                continue;
            case 'V': /* Volume command (0-15) */
                p++;
                if (*p >= '0' && *p <= '9') {
                    int vol = 0;
                    while (*p >= '0' && *p <= '9') {
                        vol = vol * 10 + (*p - '0');
                        p++;
                    }
                    if (vol >= 0 && vol <= 15) {
                        play_state[channel].volume = vol;
                    } else {
                        fprintf(stderr, "PLAY error: Invalid volume %d (must be 0-15)\n", vol);
                    }
                    p--; /* Back up for loop increment */
                } else {
                    fprintf(stderr, "PLAY error: Invalid volume specification\n");
                    p--; /* No digit, back up */
                }
                continue;
            case 'P': /* Pause/Rest command */
                p++;
                if (*p >= '0' && *p <= '9') {
                    int pause_len = 0;
                    while (*p >= '0' && *p <= '9') {
                        pause_len = pause_len * 10 + (*p - '0');
                        p++;
                    }
                    /* Check for dotted rest */
                    int dotted = 0;
                    if (*p == '.') {
                        dotted = 1;
                        p++;
                    }
                    int duration_ms = (int)((60000.0 / play_state[channel].tempo) * (4.0 / pause_len));
                    /* Apply dotted rest (1.5x duration) */
                    if (dotted) {
                        duration_ms = (int)(duration_ms * 1.5);
                    }
                    QB_GenerateRestChannel(duration_ms, channel);
                    p--; /* Back up for loop increment */
                } else {
                    fprintf(stderr, "PLAY error: Invalid pause specification\n");
                    p--; /* No digit, back up */
                }
                continue;
            case 'N': /* Note number command */
                p++;
                if (*p >= '0' && *p <= '9') {
                    int note_num = 0;
                    while (*p >= '0' && *p <= '9') {
                        note_num = note_num * 10 + (*p - '0');
                        p++;
                    }
                    if (note_num == 0) {
                        /* N0 is a rest */
                        int duration_ms = (int)((60000.0 / play_state[channel].tempo) * (4.0 / play_state[channel].duration));
                        QB_GenerateRestChannel(duration_ms, channel);
                    } else if (note_num >= 1 && note_num <= 84) {
                        /* N1-N84: note number (C in octave 0 = 1, B in octave 6 = 84) */
                        int octave = (note_num - 1) / 12;
                        int note = (note_num - 1) % 12;
                        int freq = QB_NoteToFrequency(note, octave);
                        int duration_ms = (int)((60000.0 / play_state[channel].tempo) * (4.0 / play_state[channel].duration));
                        QB_GenerateToneChannel(freq, duration_ms, play_state[channel].volume, channel);
                    } else {
                        fprintf(stderr, "PLAY error: Invalid note number %d (must be 0-84)\n", note_num);
                    }
                    p--; /* Back up for loop increment */
                } else {
                    fprintf(stderr, "PLAY error: Invalid note number specification\n");
                    p--; /* No digit, back up */
                }
                continue;
            case 'M': /* Music style/articulation command */
                p++;
                mcmd = toupper((unsigned char)*p);
                if (mcmd == 'F') { /* MF - music foreground */
                    play_state[channel].style = 0;
                    p++;
                } else if (mcmd == 'B') { /* MB - music background */
                    play_state[channel].style = 1;
                    p++;
                } else if (mcmd == 'L') { /* ML - music legato */
                    play_state[channel].articulation = 0;
                    p++;
                } else if (mcmd == 'N') { /* MN - music normal */
                    play_state[channel].articulation = 1;
                    p++;
                } else if (mcmd == 'S') { /* MS - music staccato */
                    play_state[channel].articulation = 2;
                    p++;
                } else {
                    fprintf(stderr, "PLAY error: Invalid music style command '%c'\n", *p);
                    p--; /* Invalid, back up */
                }
                continue;
            case '<': /* Octave down */
                if (play_state[channel].octave > 0) {
                    play_state[channel].octave--;
                }
                break;
            case '>': /* Octave up */
                if (play_state[channel].octave < 6) {
                    play_state[channel].octave++;
                }
                break;
            case '~': /* Tie command - connect to previous note */
                /* Note: Tie is parsed but not fully implemented */
                /* Full tie implementation would require tracking the last note's frequency */
                /* and extending its duration without a gap */
                play_state[channel].tie_active = true;
                break;
            default: break;
        }

        /* Check for sharp/flat */
        if (current_note >= 0) {
            p++;
            if (*p == '#' || *p == '+') {
                sharp = 1;
                p++;
            } else if (*p == '-') {
                flat = 1;
                p++;
            } else if (*p == '.') {
                dotted = 1;
                p++;
            } else if (*p >= '0' && *p <= '9') {
                /* Explicit duration on note (e.g., C4) */
                explicit_duration = 0;
                while (*p >= '0' && *p <= '9') {
                    explicit_duration = explicit_duration * 10 + (*p - '0');
                    p++;
                }
                /* Check for dotted after explicit duration */
                if (*p == '.') {
                    dotted = 1;
                    p++;
                }
            } else {
                p--; /* Back up for loop increment */
            }

            /* Apply sharp/flat */
            current_note += sharp;
            current_note -= flat;
            if (current_note < 0) current_note += 12;
            if (current_note > 11) current_note -= 12;

            /* Use explicit duration if provided, otherwise use current duration */
            int note_duration = (explicit_duration > 0) ? explicit_duration : play_state[channel].duration;
            int duration_ms = (int)((60000.0 / play_state[channel].tempo) * (4.0 / note_duration));
            
            /* Save original duration for articulation rest calculation */
            int play_duration = duration_ms;
            
            /* Apply dotted note (1.5x duration) */
            if (dotted) {
                duration_ms = duration_ms * 3 / 2;
            }
            
            /* Apply articulation */
            if (play_state[channel].articulation == 2) { /* Staccato - 50% duration */
                duration_ms = duration_ms / 2;
            } else if (play_state[channel].articulation == 0) { /* Legato - 110% duration */
                duration_ms = duration_ms * 11 / 10;
            } else { /* Normal - 7/8 duration */
                duration_ms = duration_ms * 7 / 8;
            }
            
            int freq = QB_NoteToFrequency(current_note, play_state[channel].octave);
            QB_GenerateToneChannel(freq, duration_ms, play_state[channel].volume, channel);
            
            /* Add rest for articulation gap (non-legato) */
            if (play_state[channel].articulation != 0) {
                int rest_ms = play_duration - duration_ms;
                if (rest_ms > 0) {
                    QB_GenerateRestChannel(rest_ms, channel);
                }
            }
        } else {
            fprintf(stderr, "PLAY warning: Unknown character '%c' in PLAY string\n", ch);
        }
        p++;
    }
}
