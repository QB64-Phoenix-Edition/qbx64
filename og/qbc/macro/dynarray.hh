//$TOKEN    REDIM
    template<typename T, unsigned numdims>
    class B_DYNARRAY
    {
    public:
        template<typename... U>
        B_DYNARRAY(U&&... dimensions)
        {
            Redim_Sizes(0,1, std::forward<U>(dimensions)...);
        }

        void Redim_Sizes(unsigned,std::size_t total_size)
        {
            container.resize(total_size);
            //fprintf(stderr, "DYNARRAY at %p: Initial size=%u, data=%p\n", this,unsigned(total_size),&container[0]);
        }

        template<typename... U>
        void Redim_Sizes(unsigned which_index,std::size_t total_size, int min, std::size_t width, U&&... dimensions)
        {
            length[which_index] = width;
            begin[which_index]  = min;
            if(which_index == 1)
                factor[which_index-1] = length[which_index-1];
            else if(which_index > 0)
                factor[which_index-1] = factor[which_index-2] * length[which_index-1];
            Redim_Sizes(which_index+1, total_size*width, std::forward<U>(dimensions)...);
        }

        void Redim(unsigned,std::size_t total_size)
        {
            container.resize(total_size);
            //fprintf(stderr, "DYNARRAY at %p: Redim to size=%u, data=%p\n", this,unsigned(total_size),&container[0]);
        }

        template<typename... U>
        void Redim(unsigned which_index,std::size_t total_size, int min, int max, U&&... dimensions)
        {
            std::size_t width = max-min+1;

            length[which_index] = width;
            begin[which_index]  = min;
            if(which_index == 1)
                factor[which_index-1] = length[which_index-1];
            else if(which_index > 0)
                factor[which_index-1] = factor[which_index-2] * length[which_index-1];
            Redim(which_index+1, total_size*width, std::forward<U>(dimensions)...);
        }

        void Erase()
        {
            for(unsigned n=0; n<numdims; ++n) { length[n]=0; begin[n]=0; }
            for(unsigned n=0; n<numdims-1; ++n) { factor[n]=0; }
            container.clear();
        }

        int Lbound(int which_index=1) const __attribute__((regparm(2)))
        {
            std::size_t i = which_index - 1; // unsigned result
            if(i >= numdims) [[unlikely]] B_ERROR(9); // subscript out of range
            return begin[i];
        }
        int Ubound(int which_index=1) const __attribute__((regparm(2)))
        {
            std::size_t i = which_index - 1; // unsigned result
            if(i >= numdims) [[unlikely]] B_ERROR(9); // subscript out of range
            return begin[i] + length[i] - 1;
        }
    private:
        T& Index(std::size_t start,unsigned) __attribute__((regparm(6)))
        {
            //if(start >= container.size()) [[unlikely]] B_ERROR(9);
            return container[start];
        }
        const T& Index(std::size_t start,unsigned) const __attribute__((regparm(6)))
        {
            //if(start >= container.size()) [[unlikely]] B_ERROR(9);
            return container[start];
        }
    public:
        template<typename... U>
        inline T& Index(std::size_t start, unsigned which_index, int index, U&&... rest)
        {
            std::size_t offs = index - begin[which_index]; // unsigned result
            if(offs >= length[which_index]) [[unlikely]] B_ERROR(9);
            if(which_index != 0) offs *= factor[which_index-1];
            return Index(start + offs, which_index+1, std::forward<U>(rest)...);
        }

        template<typename... U>
        const inline T& Index(std::size_t start, unsigned which_index, int index, U&&... rest) const
        {
            std::size_t offs = index - begin[which_index]; // unsigned result
            if(offs >= length[which_index]) [[unlikely]] B_ERROR(9);
            if(which_index != 0) offs *= factor[which_index-1];
            return Index(start + offs, which_index+1, std::forward<U>(rest)...);
        }

    private:
        void RedimUpdate();
    public:
        // Should be private, but I can't figure out the syntax
        // to "friend" these to Magic_DynWrapper<T,numdims>
        std::size_t length[numdims];
        std::size_t factor[numdims > 1 ? numdims-1 : 1];
        int         begin[numdims];
        std::vector<T> container;
    };
