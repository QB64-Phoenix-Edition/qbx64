//#include <cmath>
#include "macro/randseed.hh"

    BAS_SNG  B_RND_current()
    {
        // QB45 compatibility: Divide by 1<<24, thereby making SINGLE
        //return std::ldexp(BAS_SNG(B_RandomSeed), -24);
        return B_RandomSeed / BAS_SNG(1 << 24);
    }

    BAS_SNG  B_FuncRND()
    {
        // generate new number in sequence

        // This is what QB45 authors tried to do:
        //B_RandomSeed = (B_RandomSeed * 0x343FD + 0x269EC3u) & 0x00FFFFFF;

        // However, this is what they ended up doing because of a bug in their code:
        //B_RandomSeed = (B_RandomSeed * 0x43FD43FDu + 0xC39EC3u) & 0x00FFFFFF;
        // Which can be simplified down to this:
        B_RandomSeed = (B_RandomSeed * 0xFD43FDu + 0xC39EC3u) & 0x00FFFFFF;

        return B_RND_current();
    }
