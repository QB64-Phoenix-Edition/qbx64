#include "qbx_memory.hpp"

#include <cstdlib>
#include <cstring>

namespace QBC {
    namespace Memory {

        void Swap(void *a, void *b, std::size_t size) {
            if (!a || !b)
                return;
            char *ca = static_cast<char *>(a);
            char *cb = static_cast<char *>(b);
            for (std::size_t i = 0; i < size; ++i) {
                char tmp = ca[i];
                ca[i] = cb[i];
                cb[i] = tmp;
            }
        }

    } // namespace Memory
} // namespace QBC
