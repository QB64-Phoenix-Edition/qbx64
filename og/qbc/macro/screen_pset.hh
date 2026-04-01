#include "macro/screen_graphics.hh"

    template<typename T1,typename T2>
    void B_StmtPSET(bool step, T1 x,T2 y, int color)
    {
        auto c = CurScreen->TranslateCoord(step,x,y);
        CurScreen->SetPixel(c.first, c.second, color);
    }
