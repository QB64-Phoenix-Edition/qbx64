//$TOKEN BASE
    template<long begin, std::size_t size, typename T>
    static inline T B_StaticBoundCheck(T value)
    {
        if(std::size_t(value-begin) >= size) [[unlikely]] B_ERROR(9); // subscript out of range
        return value;
    }
