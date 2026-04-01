//$TOKEN BINARY

    BAS_INT B_ASC_MID(const std::string& s, int offset)
    {
        std::size_t p = offset-1; // produces unsigned
        if(p >= s.size()) [[unlikely]] B_ERROR(5); // illegal function call
        return BAS_UBYTE( s[p] );
    }
