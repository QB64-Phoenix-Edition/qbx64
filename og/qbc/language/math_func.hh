//$TOKEN        SIN
//$NUM_FUNCTION (N)
//$NAME         std::sin($1)

#include <cmath>

//$TOKEN        COS
//$NUM_FUNCTION (N)
//$NAME         std::cos($1)

#include <cmath>

//$TOKEN        TAN
//$NUM_FUNCTION (N)
//$NAME         std::tan($1)

#include <cmath>

//$TOKEN        _ASIN
//$NUM_FUNCTION (N)
//$NAME         std::asin($1)

#include <cmath>

//$TOKEN        _ACOS
//$NUM_FUNCTION (N)
//$NAME         std::acos($1)

#include <cmath>

//$TOKEN        ATN
//$NUM_FUNCTION (N)
//$NAME         std::atan($1)

#include <cmath>

//$TOKEN        _SINH
//$NUM_FUNCTION (N)
//$NAME         std::sinh($1)

#include <cmath>

//$TOKEN        _COSH
//$NUM_FUNCTION (N)
//$NAME         std::cosh($1)

#include <cmath>

//$TOKEN        _TANH
//$NUM_FUNCTION (N)
//$NAME         std::tanh($1)

#include <cmath>

//$TOKEN        _ASINH
//$NUM_FUNCTION (N)
//$NAME         std::asinh($1)

#include <cmath>

//$TOKEN        _ACOSH
//$NUM_FUNCTION (N)
//$NAME         std::acosh($1)

#include <cmath>

//$TOKEN        _ATANH
//$NUM_FUNCTION (N)
//$NAME         std::atanh($1)

#include <cmath>

//$TOKEN        _ATAN2
//$NUM_FUNCTION (N,N)
//$NAME         std::atan2($1, $2)

#include <cmath>

//$TOKEN        SQR
//$NUM_FUNCTION (N)
//$NAME         std::sqrt($1)

#include <cmath>

//$TOKEN        LOG
//$NUM_FUNCTION (N)
//$NAME         std::log($1)

#include <cmath>

//$TOKEN        _LOG2
//$NUM_FUNCTION (N)
//$NAME         std::log2($1)

#include <cmath>

//$TOKEN        _LOG10
//$NUM_FUNCTION (N)
//$NAME         std::log10($1)

#include <cmath>

//$TOKEN        EXP
//$NUM_FUNCTION (N)
//$NAME         std::exp($1)

#include <cmath>

//$TOKEN        _EXP2
//$NUM_FUNCTION (N)
//$NAME         std::exp2($1)

#include <cmath>

//$TOKEN        ABS
//$NUM_FUNCTION (N)

#include <cmath>

    template<typename T>
    inline typename std::enable_if<B_IsFloatType<T>::value,T>::type
           B_FuncABS(T n)
    {
        return std::fabs(n);
    }
    template<typename T>
    inline typename std::enable_if<std::is_integral<T>::value
                               && !B_IsUnsignedType<T>::value, T>::type
           B_FuncABS(T n)
    {
        return std::labs(n);
    }
    template<typename T>
    inline typename std::enable_if<B_IsUnsignedType<T>::value, T>::type
           B_FuncABS(T n)
    {
        return n;
    }

//$TOKEN        SGN
//$NUM_FUNCTION (N)

    template<typename T>
    inline typename std::enable_if<!B_IsUnsignedType<T>::value,BAS_INT>::type
           B_FuncSGN(T n)
    {
        return n < 0 ? -1 : n > 0 ? 1 : 0;
    }
    template<typename T>
    inline typename std::enable_if<B_IsUnsignedType<T>::value,BAS_INT>::type
           B_FuncSGN(T n)
    {
        return n > 0;
    }

//$TOKEN        FIX
//$NUM_FUNCTION (N)
//$NAME         std::trunc($1)

#include <cmath>

//$TOKEN        INT
//$NUM_FUNCTION (N)
//$NAME         std::floor($1)

#include <cmath>

//$TOKEN        CINT
//$NUM_FUNCTION (N)
//$NAME         BAS_INT(std::round($1))

#include <cmath>

//$TOKEN        CLNG
//$NUM_FUNCTION (N)
//$NAME         BAS_LNG(std::round($1))

#include <cmath>

//$TOKEN        CSNG
//$NUM_FUNCTION (N)
//$NAME         BAS_SNG($1)

//$TOKEN        CDBL
//$NUM_FUNCTION (N)
//$NAME         BAS_DBL($1)
