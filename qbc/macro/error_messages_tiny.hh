//$TOKEN    OPTION
#include <cstdio>

    const char* B_Error_Msg(int err)
    {
        static char errorbuf[28];
        std::sprintf(errorbuf, "ERROR %d", err);
        // Thread-safety Note: Returns a pointer to static data
        return errorbuf;
    }
