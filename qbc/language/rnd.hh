//$TOKEN        RND
//$NUM_FUNCTION (1)
// RND(1) is the same as RND without parameters

#include "macro/rndfunc.hh"

//$TOKEN        RND
//$NUM_FUNCTION (N)

#include "macro/rndfunc.hh"

    BAS_SNG  B_FuncRND(BAS_SNG n)
    {
        // n < 0     : generates a number corresponding that value
        // n > 0 or
        // n omitted : next number in sequence
        // n = 0     : returns last number generated
        if(n > 0)  return B_FuncRND();
        if(n == 0) return B_RND_current();

        // Reseed.
        static_assert(sizeof(n)==4, "BAS_SNG should be 4 bytes long");

        const unsigned char* bytes = (const unsigned char*) &n;
        unsigned dword = bytes[0] + (256u*bytes[1]) + (65536u*bytes[2]);
        // QB45 compatible formula.
        B_RandomSeed = (dword + (dword >> 24)) & 0xFFFFFF;
        return B_FuncRND();
    }

//$TOKEN        RND
//$NUM_FUNCTION 

#include "macro/rndfunc.hh"
