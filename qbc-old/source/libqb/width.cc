/**
 * width.cc - QB_WIDTH statement
 */

#include "libqb.h"

/* QB_WIDTH - Set screen or file width
 * columns: Width in characters
 * rows: Optional height in characters (default 0 for not specified)
 * Implements full buffer reallocation for SCREEN 0 text mode
 */
void QB_WIDTH(qb_int64 columns, qb_int64 rows) {
    /* Validate columns */
    if (columns < 40 || columns > 255) {
        fprintf(stderr, "WIDTH error: Invalid columns %ld (must be 40-255)\n", (long)columns);
        return;
    }

    /* If rows is 0 or not specified, keep current height */
    int new_height = (rows == 0) ? g_rt.text_height : (int)rows;
    
    /* Validate rows if specified */
    if (rows != 0 && (rows < 25 || rows > 60)) {
        fprintf(stderr, "WIDTH error: Invalid rows %ld (must be 25-60)\n", (long)rows);
        return;
    }

    /* Reallocate text buffers with new dimensions */
    QB_ReallocateTextBuffer((int)columns, new_height);
}
