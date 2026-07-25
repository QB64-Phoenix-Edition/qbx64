    int B_FuncINSTR(int pos, const std::string& haystack, const std::string& needle)
    {
        if(pos < 0) [[unlikely]] B_ERROR(5);
        std::string::size_type p = haystack.find(needle, pos-1);
        if(p == haystack.npos)
            return needle.empty() && std::size_t(pos) <= haystack.size() ? pos : 0;
        return p+1;
    }
