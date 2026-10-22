/**
 * visible_page.cc - QB_VisiblePage statement
 */

#include "libqb.h"

/* QB_VisiblePage - Set the visible text page for display
 * page: Page number to set as visible
 */
void QB_VisiblePage(qb_int64 page) {
    int p = (int)page;
    if (p >= 0 && p < g_rt.num_text_pages) {
        g_rt.visible_text_page = p;
    }
}
