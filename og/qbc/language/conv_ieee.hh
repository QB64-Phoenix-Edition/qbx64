//$TOKEN        CVS
//$NUM_FUNCTION (S)

    BAS_SNG B_FuncCVS(const std::string& s)
    {
        if(s.size() < sizeof(float)) B_ERROR(5);
        return BAS_SNG( *(const float*) &s[0] );
    }

//$TOKEN        CVD
//$NUM_FUNCTION (S)

    BAS_DBL B_FuncCVD(const std::string& s)
    {
        if(s.size() < sizeof(double)) B_ERROR(5);
        return BAS_DBL( *(const double*) &s[0] );
    }

//$TOKEN        MKS$
//$STR_FUNCTION (N)

    std::string B_FuncMKS_S(BAS_SNG v)
    {
        return std::string( reinterpret_cast<const char*>(&v),
                            reinterpret_cast<const char*>(&v) + sizeof(v) );
    }

//$TOKEN        MKD$
//$STR_FUNCTION (N)

    std::string B_FuncMKD_S(BAS_DBL v)
    {
        return std::string( reinterpret_cast<const char*>(&v),
                            reinterpret_cast<const char*>(&v) + sizeof(v) );
    }
