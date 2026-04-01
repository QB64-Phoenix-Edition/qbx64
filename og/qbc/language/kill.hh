//$TOKEN        KILL
//$STATEMENT    S

#include <cstdio>
#include "macro/error_from_errno.hh"

    void B_StmtKILL(const std::string& s)
    {
        if(std::remove(s.c_str()) < 0)
            B_ERROR_Errno();
    }
