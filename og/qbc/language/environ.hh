//$TOKEN        ENVIRON$
//$STR_FUNCTION (S)

#include <cstdlib> // getenv

    std::string B_FuncENVIRON_S(const std::string& key)
    {
        auto s = std::getenv(key.c_str());
        return s ? s : "";
    }


//$TOKEN        ENVIRON$
//$STR_FUNCTION (N)

#include <unistd.h> // environ

    std::string B_FuncENVIRON_S(int index) // Note: In QuickBASIC, the valid range for this parameter is 1-255.
    {
        if(index <= 0) B_ERROR(5); // illegal function call
        auto p = environ;
        for(; index > 1 && *p; --index) ++p;
        return *p ? *p : "";
    }

//$TOKEN        ENVIRON
//$STATEMENT    S

#include <cstdlib>
#include "macro/error_from_errno.hh"

    void B_StmtENVIRON(const std::string& s)
    {
        // Input string format: varname=value
        // If value="" or ";", varname is deleted; otherwise new value assigned
        // If = is not found, or varname is empty, error 5
        auto eqsignpos = s.find('=');
        if(eqsignpos == 0 || eqsignpos == s.npos) B_ERROR(5);
        std::string var = s.substr(0, eqsignpos), value = s.substr(eqsignpos+1);
        int err = (value.empty() || (value.size()==1 && value[0]==';'))
                    ? unsetenv(var.c_str()) // not std::
                    : setenv(var.c_str(), value.c_str(), 1); // not std::
        if(err) B_ERROR_Errno();
    }
