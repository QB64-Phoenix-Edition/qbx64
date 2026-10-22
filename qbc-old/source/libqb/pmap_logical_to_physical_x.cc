/**
 * pmap_logical_to_physical_x.cc - PMAP function
 */

#include "libqb.h"

/* PMAP functions */
double QB_PMapLogicalToPhysicalX(double logical_x) {
    return logical_x * g_rt.window_xdif - g_rt.window_xdisp;
}
