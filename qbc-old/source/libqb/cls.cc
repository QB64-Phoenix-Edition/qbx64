/**
 * cls.cc - CLS statement
 */

#include "libqb.h"

/* CLS statement */
void QB_Cls(int type) {
    switch (type) {
    case 0: /* Clear entire screen */
        QB_TextClear();
        QB_ClearScreen();
        break;
    case 1: /* Clear graphics viewport */
        QB_ClearScreen();
        break;
    case 2: /* Clear text viewport */
        QB_TextClear();
        break;
    case -1: /* Auto-detect - default to text clear for now */
    default:
        QB_TextClear();
        break;
    }
}
