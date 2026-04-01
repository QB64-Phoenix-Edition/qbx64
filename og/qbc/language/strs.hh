//$TOKEN        STR$
//$STR_FUNCTION (N)

//#include <sstream>
#include <string>

    template<typename T>
    std::string B_FuncSTR_S(T n)
    {
        return std::to_string(n);/*
        std::ostringstream s;
        s << ' ' << n;
        return s.str();*/
    }

//$TOKEN        _STR$
//$STR_FUNCTION (N)

//#include <sstream>
#include <string>

    template<typename T>
    std::string B_Func_STR_S(T n) // _STR$ = STR$ without leading space
    {
        return std::to_string(n);/*
        std::ostringstream s;
        s << n;
        return s.str();*/
    }
