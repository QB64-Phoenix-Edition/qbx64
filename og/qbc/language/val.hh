//$TOKEN        VAL
//$NUM_FUNCTION (S)

#include "macro/readfrom.hh"

    long double B_FuncVAL(const std::string& s)
    {
        long double result;
        B_ReadGeneric<long double, false>(result, s.c_str());
        return result;
    }
