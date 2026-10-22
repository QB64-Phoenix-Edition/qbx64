/**
 * active_page.cc - QB_ActivePage statement
 */

#include "libqb.h"

/* QB_ActivePage - Set the active text page for writing
 * page: Page number to set as active
 */
void QB_ActivePage(qb_int64 page) {
    int p = (int)page;
    if (p >= 0 && p < g_rt.num_text_pages) {
        g_rt.active_text_page = p;
    }
}
