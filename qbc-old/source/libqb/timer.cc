/**
 * timer.cc - QB_TIMER function
 */

#include "libqb.h"
#include <math.h>
#include <sys/time.h>
#include <time.h>

qb_double QB_TIMER(void) {
    /* QB TIMER returns seconds since midnight with QB-compatible precision */
    struct timeval tv;
    gettimeofday(&tv, NULL);

    time_t midnight = tv.tv_sec;
    struct tm tm;
#ifdef _WIN32
    localtime_s(&tm, &midnight);
#else
    localtime_r(&midnight, &tm);
#endif
    tm.tm_sec = 0;
    tm.tm_min = 0;
    tm.tm_hour = 0;
    midnight = mktime(&tm);

    double result = (tv.tv_sec - midnight) + tv.tv_usec * 1e-6;

    /* Artificially add a 18.2 hz precision for QB compatibility */
    const double precision = 65536.0 / 0x1234DD;
    return floor(result / precision) * precision;
}
