//$TOKEN        LEN
//$NUM_FUNCTION (S)

    std::size_t B_FuncLEN(const std::string& s)
    {
        return s.size();
    }

//$TOKEN        LEN
//$NUM_FUNCTION (V)

    template<typename T>
    static inline std::size_t B_FuncLEN(const T& )
    {
        return sizeof(T);
    }
