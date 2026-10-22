/**
 * rnd.cc - QB_RND function
 */

#include "libqb.h"
#include <time.h>

/* Random number generator state */
unsigned int rnd_seed = 0;

qb_double QB_RND(void) {
    if (rnd_seed == 0) {
        rnd_seed = (unsigned int)time(NULL);
    }
    rnd_seed = rnd_seed * 1103515245 + 12345;
    return (qb_double)(rnd_seed % 2147483648) / 2147483648.0;
}
