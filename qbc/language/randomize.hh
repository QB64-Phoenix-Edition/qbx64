//$TOKEN        RANDOMIZE
//$STATEMENT    N

#include "macro/randomize.hh"

    void B_StmtRANDOMIZE(BAS_DBL n)
    {
        const unsigned short* words = (const unsigned short*) (&n);
        static_assert(sizeof(n) / sizeof(*words) >= 4, "BAS_DBL should be at least 64 bits long");

        B_RANDOMIZE( words[2] ^ words[3] );
    }

//$TOKEN        RANDOMIZE
//$STATEMENT    

#include "macro/randomize.hh"
#include "macro/input.hh"

    void B_StmtRANDOMIZE()
    {
        /* INPUT "Random Number Seed (-32768 to 32767)?"; seed
           Seed = (Seed & 0xFF0000FFu) | seed
        */
        BAS_INT result = 0;
        B_StmtINPUT("Random Number Seed (-32768 to 32767)? ", result).DoCRLF();
        B_RANDOMIZE(result);
    }
