#include "qbx_midi.hpp"

namespace QBX {
    namespace Audio {

        int64_t Open(const DString &filename) {
            (void)filename;
            return 1;
        }

        void LoadMidiSoundBank(const DString &bank, const DString &options) {
            (void)bank;
            (void)options;
        }

    } // namespace Audio
} // namespace QBX
