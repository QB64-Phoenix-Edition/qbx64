/**
 * lset.cc - QB_LSET statement
 */

#include "libqb.h"
#include <string.h>

/* QB_LSET - Left-justify source in destination (modifies dest in place)
 * dest: Destination string (modified in place)
 * src: Source string to copy
 */
void QB_LSET(char *dest, const char *src) {
    if (!dest || !src) {
        if (dest)
            dest[0] = '\0';
        return;
    }

    /* Copy source to destination */
    size_t src_len = strlen(src);
    size_t dest_len = strlen(dest);

    if (src_len >= dest_len) {
        /* Source is longer or equal, just copy and truncate */
        strncpy(dest, src, dest_len);
        dest[dest_len] = '\0';
    } else {
        /* Source is shorter, copy and pad with spaces on the right */
        strcpy(dest, src);
        for (size_t i = src_len; i < dest_len; i++) {
            dest[i] = ' ';
        }
        dest[dest_len] = '\0';
    }
}
