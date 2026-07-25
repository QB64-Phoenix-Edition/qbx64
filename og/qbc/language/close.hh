//$TOKEN        CLOSE
//$STATEMENT    ?%F

#include <unistd.h>
#include "macro/filedescriptor.hh"

    void B_StmtCLOSE()
    {
        for(const auto& f: fdmap) close(f.second->fd);
        fdmap.clear();
    }
    template<typename ...T>
    void B_StmtCLOSE(BAS_INT filenumber, T&&... rest)
    {
        auto i = fdmap.find(filenumber); if(i == fdmap.end()) B_ERROR(52); // bad file number
        close(i->second->fd);
        fdmap.erase(i);

        B_StmtCLOSE(std::forward<T>(rest)...);
    }
