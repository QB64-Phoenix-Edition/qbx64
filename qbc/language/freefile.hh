//$TOKEN        FREEFILE
//$NUM_FUNCTION 

#include "macro/filedescriptor.hh"

    BAS_INT B_FuncFREEFILE()
    {
        if(fdmap.empty()) return 1;
        return fdmap.rbegin()->first + 1;
    }
