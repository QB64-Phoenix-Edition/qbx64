/**
 * inkey.cc - INKEY function
 */

#include "libqb.h"

/* INKEY function */
int QB_InKey() {
    return 0;
}

/* INKEY$ function */
std::string QB_INKEY() {
    /* Check for a key press using raylib */
    int key = GetKeyPressed();
    if (key > 0) {
        /* Convert key code to character if it's a printable ASCII key */
        if (key >= 32 && key <= 126) {
            return std::string(1, (char)key);
        }
        /* Handle special keys - return empty string for now */
        /* Could be extended to return escape sequences for function keys, etc. */
    }
    return "";
}
