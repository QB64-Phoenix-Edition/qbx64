//$TOKEN        INPUT$
//$STR_FUNCTION (N,F)

#include "macro/stream_input.hh"

    std::string B_FuncINPUT_S(int n, int filenumber) { return GET_STREAM_INPUT(filenumber).Input_N(n); }


//$TOKEN        INPUT$
//$STR_FUNCTION (N)

#include "macro/stdin.hh"

    std::string B_FuncINPUT_S(int n)                 { return GET_STDIN().Input_N(n); }
