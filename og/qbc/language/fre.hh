//$TOKEN        FRE
//$NUM_FUNCTION (S)

    BAS_UOFFS B_FuncFRE(const std::string&)
    {
        // Note: The string itself is ignored; it is evaluated though.
        // TODO: Compact all free string memory into a single block,
        //       and return the size of that block.
        return 0x7FFFFFF;
    }

//$TOKEN        FRE
//$NUM_FUNCTION (N)

    BAS_UOFFS B_FuncFRE(int mode)
    {
        switch(mode)
        {
            case -1:
                // Return the size of the largest non-string array that could be dimensioned
                return 0x7FFFFFF;
            case -2:
                // The number of unused stack space bytes
                return 0x7FFFFF;
            default:
                // The size of the next free block of string storage
                return 0x7FFFFF;
        }
    }
