/**
 * copy_video_page.cc - Copy video page
 */

#include "libqb.h"
#include <cstring>

/* Copy video page */
int QB_CopyVideoPage(int src_page, int dst_page) {
    if (src_page < 0 || src_page >= g_rt.num_video_pages || dst_page < 0 || dst_page >= g_rt.num_video_pages) {
        return -1;
    }

    if (!g_rt.video_pages[src_page] || !g_rt.video_pages[dst_page]) {
        return -1;
    }

    memcpy(g_rt.video_pages[dst_page], g_rt.video_pages[src_page], g_rt.width * g_rt.height * sizeof(unsigned int));
    return 0;
}
