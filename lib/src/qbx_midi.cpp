#include "qbx_midi.hpp"

namespace QBC {
    namespace Audio {

        int32_t Open(const DString &filename) {
            (void)filename;
            return 1;
        }

        void LoadMidiSoundBank(const DString &bank, const DString &options) {
            (void)bank;
            (void)options;
        }

    } // namespace Audio
} // namespace QBC
