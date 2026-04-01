//$TOKEN        FILEATTR
//$NUM_FUNCTION (N,N)

#include "macro/filedescriptor.hh"

    int B_FuncFILEATTR(int filenumber, int attribute)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        switch(attribute)
        {
            case 2: return i->fd; // file handle
            case 1: return 1 << (i->mode_bitmask >> 4); // file mode: 1=INPUT, 2=OUTPUT, 4=RANDOM, 8=APPEND, 32=BINARY
        }
        B_ERROR(5); // illegal function call
    }
