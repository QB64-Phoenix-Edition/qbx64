//$TOKEN        DATE$
//$STATEMENT    =S

#include "macro/times.hh"

    void B_StmtDATE_S(const std::string& d)
    {
        // accepted formats:  mm-dd-yy, mm-dd-yyyy, mm/dd/yy, mm/dd/yyyy
        TrySetTime(d + " " + B_FuncTIME_S()); // date + time
    }

//$TOKEN        DATE$
//$STR_FUNCTION 

#include "macro/dates.hh"
