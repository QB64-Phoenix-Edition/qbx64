    std::string B_FuncUCASE_S(const std::string& s)
    {
        std::string result = s;
        for(char& c: result) c = std::toupper(c);
        return result;
    }
