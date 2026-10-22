/**
 * mid_statement.cc - QB_MID statement (modifies string in place)
 */

#include "libqb.h"

/* QB_MID_Statement - Modify string in place
 * target: String variable to modify
 * start: Starting position (1-based)
 * length: Length of substring to replace
 * replacement: Replacement string
 */
void QB_MID_Statement(std::string &target, qb_int64 start, qb_int64 length, const std::string &replacement) {
    /* Validate parameters */
    if (start < 1)
        start = 1;
    if (length < 0)
        length = 0;

    /* Convert to 0-based index */
    size_t start_idx = (size_t)(start - 1);

    /* Ensure start is within bounds */
    if (start_idx >= target.length()) {
        /* If start is beyond string, pad with spaces if needed */
        if (start_idx > target.length()) {
            target.resize(start_idx, ' ');
        }
        target += replacement;
        return;
    }

    /* Calculate actual replacement length */
    size_t replace_len = (size_t)length;
    if (replace_len > replacement.length()) {
        replace_len = replacement.length();
    }

    /* Replace substring */
    size_t end_idx = start_idx + replace_len;
    if (end_idx > target.length()) {
        /* Extend string if needed */
        target.resize(end_idx, ' ');
    }

    target.replace(start_idx, replace_len, replacement.substr(0, replace_len));
}
