#include "qbx_midi.hpp"

namespace QBC {

    int32_t func__sndopen(const DString &filename) {
        (void)filename;
        return 1;
    }

    void sub__midisoundbank(const DString &bank, const DString &options) {
        (void)bank;
        (void)options;
    }

} // namespace QBC
