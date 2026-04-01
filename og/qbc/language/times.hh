//$TOKEN        TIME$
//$STATEMENT    =S

#include "macro/dates.hh"

    void B_StmtTIME_S(const std::string& t)
    {
        // accepted formats: hh, hh:mm, hh:mm:ss
        TrySetTime(B_FuncDATE_S() + " " + t); // date + time
    }

//$TOKEN        TIME$
//$STR_FUNCTION 

#include "macro/times.hh"
