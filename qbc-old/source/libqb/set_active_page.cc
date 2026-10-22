/**
 * set_active_page.cc - Set active video page
 */

#include "libqb.h"

/* Set active video page */
int QB_SetActivePage(int page) {
    if (page < 0 || page >= g_rt.num_video_pages) {
        return -1;
    }
    g_rt.active_video_page = page;
    return 0;
}
