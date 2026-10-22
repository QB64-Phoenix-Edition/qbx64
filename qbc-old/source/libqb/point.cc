/**
 * point.cc - QB_POINT function
 */

#include "libqb.h"

/* QB_POINT - Returns color at pixel (x, y) */
qb_int64 QB_POINT(qb_int64 x, qb_int64 y) {
    if (!g_rt.graphics_buffer || x < 0 || y < 0 || x >= g_rt.width || y >= g_rt.height) {
        return -1; /* Out of bounds */
    }
    int index = (y * g_rt.width + x);
    return g_rt.graphics_buffer[index] & 0xFFFFFF; /* Return RGB value (24 bits) */
}
