//$TOKEN        SPACE$
//$STR_FUNCTION (N)

    std::string B_FuncSPACE_S(long n)
    {
        if(n < 0) [[unlikely]] B_ERROR(5); // illegal function call
        return std::string(n, ' ');
    }
