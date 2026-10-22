/**
 * pmap_logical_to_physical_y.cc - PMAP function
 */

#include "libqb.h"

double QB_PMapLogicalToPhysicalY(double logical_y) {
    return logical_y * g_rt.window_ydif - g_rt.window_ydisp;
}
