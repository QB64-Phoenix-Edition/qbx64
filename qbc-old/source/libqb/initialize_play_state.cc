/**
 * initialize_play_state.cc - Initialize PLAY state with defaults
 */

#include "libqb.h"

/* Initialize PLAY state with defaults */
int QB_InitializePlayState(QB_PlayState *state) {
    if (!state) {
        return -1;
    }

    state->octave = 4;       /* Default octave 4 */
    state->duration = 4;     /* Default quarter note */
    state->tempo = 120;      /* Default 120 quarter notes per minute */
    state->volume = 15;      /* Maximum volume */
    state->style = 0;        /* Foreground (MF) */
    state->articulation = 1; /* Normal (MN) */
    state->last_note = -1;   /* No last note */
    state->tie_active = false;
    state->voice = 0;        /* Default voice 0 */

    return 0;
}
