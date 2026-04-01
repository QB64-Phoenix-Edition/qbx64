#include "macro/filedescriptor.hh"

    InputStreamBase& GET_STREAM_INPUT(int filenumber)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        if(!i->second->readable) B_ERROR(54); // bad file mode
        return i->second->fpin;
    }
