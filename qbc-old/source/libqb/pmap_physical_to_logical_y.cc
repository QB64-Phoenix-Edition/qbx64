/**
 * pmap_physical_to_logical_y.cc - PMAP function
 */

#include "libqb.h"

double QB_PMapPhysicalToLogicalY(double physical_y) {
    return (physical_y + g_rt.window_ydisp) / g_rt.window_ydif;
}
