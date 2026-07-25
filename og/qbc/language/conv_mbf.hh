//$TOKEN        CVSMBF
//$NUM_FUNCTION (S)

    BAS_SNG B_FuncCVSMBF(const std::string& s)
    {
        if(s.size() < sizeof(float)) B_ERROR(5);
        #warning "FIXME: CVSMBF is not implemented"
        // Convert MBF into IEEE float
    }

//$TOKEN        CVDMBF
//$NUM_FUNCTION (S)

    BAS_DBL B_FuncCVDMBF(const std::string& s)
    {
        if(s.size() < sizeof(double)) B_ERROR(5);
        #warning "FIXME: CVDMBF is not implemented"
        // Convert MBF into IEEE double
    }

//$TOKEN        MKSMBF$
//$STR_FUNCTION (N)

    std::string B_FuncMKSMBF_S(BAS_SNG v)
    {
        #warning "FIXME: MKSMBF$ is not implemented"
        // Convert IEEE float into Microsoft Binary Number
    }

//$TOKEN        MKDMBF$
//$STR_FUNCTION (N)

    std::string B_FuncMKDMBF_S(BAS_DBL v)
    {
        #warning "FIXME: MKDMBF$ is not implemented"
        // Convert IEEE double into Microsoft Binary Number
    }
