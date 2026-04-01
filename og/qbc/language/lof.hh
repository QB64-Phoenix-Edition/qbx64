//$TOKEN        LOF
//$NUM_FUNCTION (F)

#include <sys/stat.h>
#include <unistd.h>
#include "macro/filedescriptor.hh"

    std::size_t B_FuncLOF(BAS_INT filenumber)
    {
        auto i = fdmap.find(filenumber);
        if(i == fdmap.end()) B_ERROR(52); // bad file number
        struct stat tmp;
        if(fstat(i->second.fd, &tmp) < 0) B_ERROR_Errno();
        return tmp.st_size;
    }
