/**
 * error.cc - QB_Error function
 */

#include "libqb.h"
#include <stdio.h>
#include <stdlib.h>

/* QB_Error - Error handling function */
void QB_Error(int error_code) {
    /* QBASIC error codes:
     * 1: NEXT without FOR
     * 2: Syntax error
     * 3: RETURN without GOSUB
     * 4: Out of DATA
     * 5: Illegal function call
     * 6: Overflow
     * 7: Out of memory
     * 8: Label not defined
     * 9: Subscript out of range
     * 10: Duplicate definition
     * 11: Division by zero
     * 12: Type mismatch
     * 13: Illegal direct
     * 14: String too long
     * 15: String formula too complex
     * 16: String expression too complex
     * 17: Cannot continue
     * 18: Function not defined
     * 19: No RESUME
     * 20: RESUME without error
     * 24: Device timeout
     * 25: Device fault
     * 26: FOR without NEXT
     * 27: Out of paper
     * 28: Undefined user function
     * 29: WRITE fault
     * 30: Buffer overflow
     * 33: Internal error
     * 50: FIELD overflow
     * 51: Internal error
     * 52: Bad file number
     * 53: File not found
     * 54: Bad file mode
     * 55: File already open
     * 56: FIELD statement active
     * 57: Device I/O error
     * 58: File already exists
     * 59: Bad record length
     * 61: Disk full
     * 62: Input past end of file
     * 63: Bad record number
     * 64: Bad file name
     * 67: Too many files
     * 68: Device unavailable
     * 69: Communication buffer overflow
     * 70: Permission denied
     * 71: Disk not ready
     * 72: Disk media error
     * 73: Feature unavailable
     * 74: Rename across disks
     * 75: Path/File access error
     * 76: Path not found
     */
    fprintf(stderr, "Runtime error %d\n", error_code);
    QB_Shutdown();
    exit(1);
}
