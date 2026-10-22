/**
 * pmap_physical_to_logical_x.cc - PMAP function
 */

#include "libqb.h"

double QB_PMapPhysicalToLogicalX(double physical_x) {
    return (physical_x + g_rt.window_xdisp) / g_rt.window_xdif;
}
