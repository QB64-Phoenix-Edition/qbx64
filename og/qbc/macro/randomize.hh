#include "macro/randseed.hh"

    void B_RANDOMIZE(unsigned short i) // Internal function
    {
        // QB45 compatibility: New seed is inserted into the middle, i.e. FFxxxxFF
        B_RandomSeed = (B_RandomSeed & ~0x00FFFF00u) | ((i & 0xFFFFu) << 8);
    }
