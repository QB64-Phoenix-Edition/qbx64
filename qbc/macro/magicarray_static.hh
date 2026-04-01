//$TOKEN        $STATIC

#include "macro/magicarray.hh"

    template<typename T, unsigned numdims>
    class Magic_StaticWrapper: public MagicBase<T>
    {
    public:
        template<typename... U>
        Magic_StaticWrapper(T* d, U&&... dimensions) : data(d)
        {
            totalsize = InitDimensions(0, std::forward<U>(dimensions)...);
        }

        inline ~Magic_StaticWrapper() {}

        virtual void Erase()
        {
            for(std::size_t a=0; a<totalsize; ++a) data[a] = T();
        }

        virtual int Lbound(int which_index) const
        {
            std::size_t i = which_index - 1; // unsigned result
            if(i >= numdims) [[unlikely]] B_ERROR(9); // subscript out of range
            return begin[i];
        }
        virtual int Ubound(int which_index) const
        {
            std::size_t i = which_index - 1; // unsigned result
            if(i >= numdims) [[unlikely]] B_ERROR(9); // subscript out of range
            //fprintf(stderr, "STATIC Begin[%u]=%X, length[%u]=%X, Ubound=%X\n", int(i),int(begin[i]),int(i),int(length[i]),int(begin[i]+length[i]-1));
            return begin[i] + length[i] - 1;
        }

        virtual T& Index(std::initializer_list<long>&& indexes)
        {
            std::size_t start       = 0;
            unsigned    which_index = 0;
            for(int index: indexes)
            {
                std::size_t offs = index - begin[which_index]; // unsigned result
                if(which_index != 0) offs *= factor[which_index-1];
                start += offs;
                ++which_index;
            }
            if(which_index != numdims || start >= totalsize) [[unlikely]] B_ERROR(9); // subscript out of range
            return data[start];
        }

        virtual const T& Index(std::initializer_list<long>&& indexes) const
        {
            std::size_t start       = 0;
            unsigned    which_index = 0;
            for(int index: indexes)
            {
                std::size_t offs = index - begin[which_index]; // unsigned result
                if(which_index != 0) offs *= factor[which_index-1];
                start += offs;
                ++which_index;
            }
            if(which_index != numdims || start >= totalsize) [[unlikely]] B_ERROR(9); // subscript out of range
            return data[start];
        }

    private:
        static inline std::size_t InitDimensions(unsigned)
        {
            return 1;
        }

        template<typename... U>
        inline std::size_t InitDimensions(unsigned which_index, int min, std::size_t width, U&&... dimensions)
        {
            length[which_index] = width;
            begin[which_index]  = min;
            if(which_index == 1)
                factor[which_index-1] = length[which_index-1];
            else if(which_index > 0)
                factor[which_index-1] = factor[which_index-2] * length[which_index-1];
            return width * InitDimensions(which_index+1, std::forward<U>(dimensions)...);
        }
    private:
        T* data;
        std::size_t length[numdims];
        std::size_t factor[numdims > 1 ? numdims-1 : 1];
        int         begin[numdims];
        std::size_t totalsize;
    };

    template<typename T, typename... U>
    inline std::unique_ptr<MagicBase<T>> B_StaticMagic(T* data, U&&... dimensions)
    {
        return std::unique_ptr<MagicBase<T>> ( new Magic_StaticWrapper<T, sizeof...(dimensions) / 2>
                   (data, std::forward<U>(dimensions)...) );
    }
