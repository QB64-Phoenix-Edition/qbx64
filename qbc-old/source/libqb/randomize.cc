/**
 * randomize.cc - QB_RANDOMIZE statement
 */

#include "libqb.h"
#include <time.h>

/* External random seed */
extern unsigned int rnd_seed;

void QB_RANDOMIZE(qb_double seed) {
    if (seed == 0) {
        rnd_seed = (unsigned int)time(NULL);
    } else {
        rnd_seed = (unsigned int)seed;
    }
}
