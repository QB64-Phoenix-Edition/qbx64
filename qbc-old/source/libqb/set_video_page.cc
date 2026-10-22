/**
 * set_video_page.cc - Video page functions
 */

#include "libqb.h"
#include <cstdlib>
#include <cstring>

/* Set video page */
int QB_SetVideoPage(int page) {
    if (page < 0 || page >= g_rt.max_video_pages) {
        return -1;
    }

    /* Allocate page if not already allocated */
    if (g_rt.video_pages[page] == NULL) {
        g_rt.video_pages[page] = (unsigned int *)malloc(g_rt.width * g_rt.height * sizeof(unsigned int));
        if (!g_rt.video_pages[page]) {
            return -1;
        }
        memset(g_rt.video_pages[page], 0, g_rt.width * g_rt.height * sizeof(unsigned int));
        g_rt.num_video_pages = page + 1;
    }

    g_rt.current_video_page = page;
    return 0;
}
