//$TOKEN        CHDIR
//$STATEMENT    S

#include <unistd.h>
#include "macro/error_from_errno.hh"

    void B_StmtCHDIR(const std::string& s)
    {
        if(chdir(s.c_str()) < 0)
            B_ERROR_Errno();
    }

//$TOKEN        MKDIR
//$STATEMENT    S

#include <unistd.h>
#include "macro/error_from_errno.hh"

    void B_StmtMKDIR(const std::string& s)
    {
        if(mkdir(s.c_str(), 0755) < 0)
            B_ERROR_Errno();
    }

//$TOKEN        RMDIR
//$STATEMENT    S

#include <cstdio>
#include "macro/error_from_errno.hh"

    void B_StmtRMDIR(const std::string& s)
    {
        if(std::remove(s.c_str()) < 0)
            B_ERROR_Errno();
    }
