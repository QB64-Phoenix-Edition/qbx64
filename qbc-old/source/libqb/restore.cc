/**
 * restore.cc - QB_RESTORE statement
 */

#include "libqb.h"

/* External global data pointer */
extern size_t B_DataPtr;

/* QB_RESTORE - Reset data pointer to specified value */
void QB_RESTORE(size_t data_ptr) {
    B_DataPtr = data_ptr;
}
