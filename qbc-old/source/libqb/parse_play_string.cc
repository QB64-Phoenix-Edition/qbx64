/**
 * parse_play_string.cc - Parse and execute PLAY string (synchronous playback)
 */

#include "libqb.h"
#include <cctype>
#include <cstdio>

/* External sound globals */
extern AudioStream audio_stream;
extern bool audio_device_open;
extern bool audio_playing;
extern int audio_buf_count;

/* External helper functions */
extern bool ring_push(int16_t sample);
extern int ring_drain(int16_t *buf, int max_count);
extern void ring_clear(void);
extern int QB_InitializePlayState(QB_PlayState *state);
extern int QB_NoteToFrequency(int note, int octave);
extern void QB_GenerateTone(int frequency, int duration_ms, int volume);
extern void QB_GenerateRest(int duration_ms);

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

/* Parse and execute PLAY string (synchronous playback) */
void QB_ParsePlayString(const char *play_string) {
    if (!play_string) {
        return;
    }

    QB_PlayState state;
    QB_InitializePlayState(&state);

    const char *p = play_string;
    int current_note = -1;
    int current_accidental = 0; /* 0 = natural, 1 = sharp, -1 = flat */
    bool dotted = false;
    int note_duration = state.duration;

    while (*p) {
        char ch = toupper((unsigned char)*p);

        /* Skip whitespace */
        if (isspace((unsigned char)ch)) {
            p++;
            continue;
        }

        /* Parse commands */
        switch (ch) {
        case 'A':
        case 'B':
        case 'C':
        case 'D':
        case 'E':
        case 'F':
        case 'G': {
            /* Note letter */
            current_note = ch - 'A';
            if (current_note > 4)
                current_note--; /* Skip E-F gap */

            /* Map note letters to indices in note_frequencies array */
            /* A=9, B=11, C=0, D=2, E=4, F=5, G=7 */
            switch (ch) {
            case 'A':
                current_note = 9;
                break;
            case 'B':
                current_note = 11;
                break;
            case 'C':
                current_note = 0;
                break;
            case 'D':
                current_note = 2;
                break;
            case 'E':
                current_note = 4;
                break;
            case 'F':
                current_note = 5;
                break;
            case 'G':
                current_note = 7;
                break;
            }

            p++;

            /* Check for accidental */
            if (*p == '#' || *p == '+') {
                current_accidental = 1;
                p++;
            } else if (*p == '-') {
                current_accidental = -1;
                p++;
            } else {
                current_accidental = 0;
            }

            /* Apply accidental */
            current_note += current_accidental;

            /* Check for dotted note */
            dotted = false;
            if (*p == '.') {
                dotted = true;
                p++;
            }

            /* Check for explicit duration */
            if (isdigit((unsigned char)*p)) {
                int dur = 0;
                while (isdigit((unsigned char)*p)) {
                    dur = dur * 10 + (*p - '0');
                    p++;
                }
                if (dur > 0 && dur <= 64) {
                    note_duration = dur;
                }
            } else {
                note_duration = state.duration;
            }

            /* Calculate duration in milliseconds */
            /* Quarter note duration = 60000 / tempo */
            /* L1 = whole note = 4 * quarter note */
            /* L4 = quarter note = 1 * quarter note */
            /* L8 = eighth note = 0.5 * quarter note */
            double quarter_ms = 60000.0 / state.tempo;
            double duration_ms = (4.0 / note_duration) * quarter_ms;

            /* Apply dotted note (1.5x duration) */
            if (dotted) {
                duration_ms *= 1.5;
            }

            /* Apply articulation */
            double play_duration = duration_ms;
            if (state.articulation == 0) {
                /* Legato - full duration */
                play_duration = duration_ms;
            } else if (state.articulation == 1) {
                /* Normal - 7/8 of duration */
                play_duration = duration_ms * 0.875;
            } else if (state.articulation == 2) {
                /* Staccato - 1/2 of duration */
                play_duration = duration_ms * 0.5;
            }

            /* Generate the tone */
            int freq = QB_NoteToFrequency(current_note, state.octave);
            if (freq > 0) {
                QB_GenerateTone(freq, (int)play_duration, state.volume);

                /* Add rest for articulation gap */
                if (state.articulation != 0) {
                    int rest_ms = (int)(duration_ms - play_duration);
                    if (rest_ms > 0) {
                        QB_GenerateRest(rest_ms);
                    }
                }
            }

            state.last_note = current_note;
            current_accidental = 0;
            break;
        }

        case 'O': {
            /* Octave command: O0-O6 or On (next octave) */
            p++;
            if (*p == 'n' || *p == 'N') {
                /* On - next octave */
                if (state.octave < 6) {
                    state.octave++;
                }
                p++;
            } else if (isdigit((unsigned char)*p)) {
                int oct = 0;
                while (isdigit((unsigned char)*p)) {
                    oct = oct * 10 + (*p - '0');
                    p++;
                }
                if (oct >= 0 && oct <= 6) {
                    state.octave = oct;
                } else {
                    fprintf(stderr, "PLAY error: Invalid octave %d (must be 0-6)\n", oct);
                }
            } else {
                fprintf(stderr, "PLAY error: Missing octave value\n");
            }
            break;
        }

        case 'L': {
            /* Length command: L1-L64 */
            p++;
            if (isdigit((unsigned char)*p)) {
                int len = 0;
                while (isdigit((unsigned char)*p)) {
                    len = len * 10 + (*p - '0');
                    p++;
                }
                if (len >= 1 && len <= 64) {
                    state.duration = len;
                } else {
                    fprintf(stderr, "PLAY error: Invalid length %d (must be 1-64)\n", len);
                }
            } else {
                fprintf(stderr, "PLAY error: Missing length value\n");
            }
            break;
        }

        case 'T': {
            /* Tempo command: T32-T255 */
            p++;
            if (isdigit((unsigned char)*p)) {
                int tmp = 0;
                while (isdigit((unsigned char)*p)) {
                    tmp = tmp * 10 + (*p - '0');
                    p++;
                }
                if (tmp >= 32 && tmp <= 255) {
                    state.tempo = tmp;
                } else {
                    fprintf(stderr, "PLAY error: Invalid tempo %d (must be 32-255)\n", tmp);
                }
            } else {
                fprintf(stderr, "PLAY error: Missing tempo value\n");
            }
            break;
        }

        case 'V': {
            /* Volume command: V0-V15 or Voice command: V0-V2 (Tandy/PCjr) */
            p++;
            if (isdigit((unsigned char)*p)) {
                int val = 0;
                while (isdigit((unsigned char)*p)) {
                    val = val * 10 + (*p - '0');
                    p++;
                }
                /* Check if followed by note letter (volume) or not (voice) */
                if (val >= 0 && val <= 2 && !isalpha((unsigned char)*p)) {
                    /* Voice selection (Tandy/PCjr 3-voice) */
                    state.voice = val;
                } else if (val >= 0 && val <= 15) {
                    /* Volume */
                    state.volume = val;
                } else {
                    fprintf(stderr, "PLAY error: Invalid V value %d\n", val);
                }
            } else {
                fprintf(stderr, "PLAY error: Missing V value\n");
            }
            break;
        }

        case 'P': {
            /* Pause/Rest command */
            p++;

            /* Check for dotted rest */
            dotted = false;
            if (*p == '.') {
                dotted = true;
                p++;
            }

            /* Check for explicit duration */
            if (isdigit((unsigned char)*p)) {
                int dur = 0;
                while (isdigit((unsigned char)*p)) {
                    dur = dur * 10 + (*p - '0');
                    p++;
                }
                if (dur > 0 && dur <= 64) {
                    note_duration = dur;
                }
            } else {
                note_duration = state.duration;
            }

            /* Calculate duration in milliseconds */
            double quarter_ms = 60000.0 / state.tempo;
            double duration_ms = (4.0 / note_duration) * quarter_ms;

            /* Apply dotted rest */
            if (dotted) {
                duration_ms *= 1.5;
            }

            QB_GenerateRest((int)duration_ms);
            break;
        }

        case '~': {
            /* Tie command - ties previous note to next note */
            state.tie_active = true;
            p++;
            break;
        }

        case 'M': {
            /* Music style/articulation commands */
            p++;
            if (*p) {
                char next_ch = toupper((unsigned char)*p);
                if (next_ch == 'F') {
                    /* MF - Music Foreground */
                    state.style = 0;
                    p++;
                } else if (next_ch == 'B') {
                    /* MB - Music Background */
                    state.style = 1;
                    p++;
                } else if (next_ch == 'L') {
                    /* ML - Music Legato */
                    state.articulation = 0;
                    p++;
                } else if (next_ch == 'N') {
                    /* MN - Music Normal */
                    state.articulation = 1;
                    p++;
                } else if (next_ch == 'S') {
                    /* MS - Music Staccato */
                    state.articulation = 2;
                    p++;
                } else {
                    fprintf(stderr, "PLAY error: Invalid M command '%c'\n", next_ch);
                    p++;
                }
            } else {
                fprintf(stderr, "PLAY error: Missing M command\n");
            }
            break;
        }

        case '>': {
            /* Increase octave */
            if (state.octave < 6) {
                state.octave++;
            }
            p++;
            break;
        }

        case '<': {
            /* Decrease octave */
            if (state.octave > 0) {
                state.octave--;
            }
            p++;
            break;
        }

        case 'N': {
            /* Note number command: N0-N84 */
            /* N0 is a rest, N1-N84 are notes (N1 = C in octave 0) */
            p++;
            if (isdigit((unsigned char)*p)) {
                int note_num = 0;
                while (isdigit((unsigned char)*p)) {
                    note_num = note_num * 10 + (*p - '0');
                    p++;
                }
                if (note_num == 0) {
                    /* Rest */
                    double quarter_ms = 60000.0 / state.tempo;
                    double duration_ms = (4.0 / state.duration) * quarter_ms;
                    QB_GenerateRest((int)duration_ms);
                } else if (note_num >= 1 && note_num <= 84) {
                    /* Convert note number to note and octave */
                    /* N1 = C0, N2 = C#0, ..., N12 = B0, N13 = C1, etc. */
                    int note_idx = (note_num - 1) % 12;
                    int oct = (note_num - 1) / 12;

                    double quarter_ms = 60000.0 / state.tempo;
                    double duration_ms = (4.0 / state.duration) * quarter_ms;

                    int freq = QB_NoteToFrequency(note_idx, oct);
                    if (freq > 0) {
                        QB_GenerateTone(freq, (int)duration_ms, state.volume);
                    }
                } else {
                    fprintf(stderr, "PLAY error: Invalid note number %d (must be 0-84)\n", note_num);
                }
            } else {
                fprintf(stderr, "PLAY error: Missing note number\n");
            }
            break;
        }

        case 'X': {
            /* Execute substring - not implemented for simplicity */
            fprintf(stderr, "PLAY warning: X command (substring) not supported\n");
            p++;
            break;
        }

        default:
            /* Unknown character - skip */
            fprintf(stderr, "PLAY warning: Unknown character '%c' in PLAY string\n", ch);
            p++;
            break;
        }
    }

    /* Play the buffered audio via raylib */
    if (audio_device_open && audio_buf_count > 0) {
        /* Calculate total duration for sleep */
        double duration_sec = (double)audio_buf_count / SAMPLE_RATE;
        int sleep_ms = (int)(duration_sec * 1000.0);

        /* Feed samples to audio stream and wait for playback */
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

        /* Wait for remaining audio to drain */
        qb_sleep_ms(sleep_ms);

        /* Stop and clear */
        StopAudioStream(audio_stream);
        audio_playing = false;
        ring_clear();
    }
}
