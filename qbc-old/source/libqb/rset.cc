/**
 * rset.cc - QB_RSET statement
 */

#include "libqb.h"
#include <string.h>

/* QB_RSET - Right-justify source in destination (modifies dest in place)
 * dest: Destination string (modified in place)
 * src: Source string to copy
 */
void QB_RSET(char *dest, const char *src) {
    if (!dest || !src) {
        if (dest)
            dest[0] = '\0';
        return;
    }

    size_t src_len = strlen(src);
    size_t dest_len = strlen(dest);

    if (src_len >= dest_len) {
        /* Source is longer or equal, just copy and truncate */
        strncpy(dest, src, dest_len);
        dest[dest_len] = '\0';
    } else {
        /* Source is shorter, pad with spaces on the left */
        size_t padding = dest_len - src_len;
        /* Fill left with spaces */
        for (size_t i = 0; i < padding; i++) {
            dest[i] = ' ';
        }
        /* Copy source to the right */
        strcpy(dest + padding, src);
        dest[dest_len] = '\0';
    }
}
