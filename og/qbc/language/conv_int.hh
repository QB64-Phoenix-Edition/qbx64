//$TOKEN        CVI
//$NUM_FUNCTION (S)

    BAS_INT B_FuncCVI(const std::string& s)
    {
        if(s.size() < 2) B_ERROR(5);
        BAS_UINT result = BAS_UINT(BAS_UBYTE(s[0]))
        result         |= (BAS_UINT(BAS_UBYTE(s[1])) << 8);
        // automatic conversion to signed
        return result;
    }

//$TOKEN        CVL
//$NUM_FUNCTION (S)

    BAS_LNG B_FuncCVL(const std::string& s)
    {
        if(s.size() < 4) B_ERROR(5);
        BAS_ULONG result = BAS_ULONG(BAS_UBYTE(s[0]))
        result         |= (BAS_ULONG(BAS_UBYTE(s[1])) << 8);
        result         |= (BAS_ULONG(BAS_UBYTE(s[2])) <<16);
        result         |= (BAS_ULONG(BAS_UBYTE(s[3])) <<24);
        // automatic conversion to signed
        return result;
    }

//$TOKEN        MKI$
//$STR_FUNCTION (N)

    std::string B_FuncMKI_S(BAS_INT v)
    {
        BAS_UINT vv = v;
        return std::string{{ char(vv & 0xFF),
                             char((vv >> 8) & 0xFF)
                          }};
    }

//$TOKEN        MKL$
//$STR_FUNCTION (N)

    std::string B_FuncMKL_S(BAS_LNG v)
    {
        BAS_ULONG vv = v;
        return std::string{{ char(vv & 0xFF),
                             char((vv >> 8) & 0xFF),
                             char((vv >> 16) & 0xFF),
                             char((vv >> 24) & 0xFF)
                          }};
    }
