#include "macro/input_methods.hh"

    template<typename I>
    void B_InputTo(I& ) {}

    template<typename I, typename U, typename...T>
    void B_InputTo(I& i, U& target, T&&... targets)
    {
        i.InputTo(target);
        B_InputTo(i, std::forward<T>(targets)...);
    }
