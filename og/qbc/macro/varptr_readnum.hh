#include "macro/varptr_tags.hh"

    // VARPTR_Read*() are used by DRAW and PLAY.
    template<typename CharP>
    long double VARPTR_ReadNum(CharP s)
    {
        unsigned long offs = 0;
        for(unsigned n=0; n<sizeof(offs); ++n)
        {
            offs |= ((unsigned long)((unsigned char)s[n+1])) << (n*8);
        }
        switch( (unsigned char) s[0])
        {
            #define t(t,v,type) case t: return *retinterpret_cast<const v*>(offs);
            VARPTR_TAG_List_Num(t)
            #undef t
        }
        B_ERROR(5);
    }
