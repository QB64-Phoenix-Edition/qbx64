//$TOKEN        STRING$
//$STR_FUNCTION (N,N)

    std::string B_FuncSTRING_S(long n, int i)
    {
        if(unlikely(i < 0 || i > 255)) B_ERROR(5); // illegal function call
        return std::string(n, (char) i);
    }

//$TOKEN        STRING$
//$STR_FUNCTION (N,S)

    std::string B_FuncSTRING_S(long n, const std::string& s)
    {
        if(unlikely(s.empty())) B_ERROR(5); // illegal function call
        return std::string(n, s[0]);
    }
