//$TOKEN    BYVAL

#include <memory> // shared_ptr

    /* Magical arrays are arrays that have the following properties:
     * They are arrays and they have a type.
     *
     *
     * Any other aspects are runtime variants:
     *
     *   Number of dimensions?
     *   Initialized by a static array?
     *   Initialized by a dynamic array?
     *   Initialized by another magic array? - Not supported by QB
     *   Minimums and maximums on each dimension
     *
     *   REDIM is not allowed on a magic array, so at least there's that.
     *   But ERASE is.
     */

    template<typename T>
    class MagicBase
    {
    public:
        virtual ~MagicBase() { }
        virtual void Erase() = 0;
        virtual int Lbound(int which_index) const = 0;
        virtual int Ubound(int which_index) const = 0;

        virtual T& Index(std::initializer_list<long>&& indexes) = 0;
        virtual const T& Index(std::initializer_list<long>&& indexes) const = 0;
    };

    template<typename T>
    class B_MAGICARRAY
    {
    public:
        // Initializing with another magic array:
        //B_MAGICARRAY(const B_MAGICARRAY<T>& b) : impl(b.impl) { }

        // Initializing with a custom implementation:
        B_MAGICARRAY(std::unique_ptr<MagicBase<T>>&& i) : impl(std::move(i)) { }

              T& Index(std::initializer_list<long>&& indexes)       { return impl->Index( std::move(indexes) ); }
        const T& Index(std::initializer_list<long>&& indexes) const { return impl->Index( std::move(indexes) ); }

        void Erase()                     { impl->Erase(); }
        int Lbound(int dimindex=1) const { return impl->Lbound(dimindex); }
        int Ubound(int dimindex=1) const { return impl->Ubound(dimindex); }

        // REDIM is not permitted for parameter arrays
        // void Redim(unsigned numdims, ...);

        B_MAGICARRAY<T>& operator=(const B_MAGICARRAY<T>&) = delete;

    private:
        std::unique_ptr<MagicBase<T>> impl;
    };
