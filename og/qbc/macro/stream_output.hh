#include "macro/filedescriptor.hh"

    PrintStreamBase& GET_STREAM_OUTPUT(int filenumber)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        if(!i->second->writable) B_ERROR(54); // bad file mode

        return i->second->fpout;
    }
