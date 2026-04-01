    template<typename T>
    int B_SPCorTAB(const T&)
    {
        static_assert(0, "SPC or TAB functions cannot be invoked directly. They are part of the PRINT statement syntax.");
        return 0;
    }
