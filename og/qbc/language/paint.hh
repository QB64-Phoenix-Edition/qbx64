//$TOKEN        PAINT
//$STATEMENT    [<STEP>] (N,N),S?,n?,s

#include "macro/paint.hh"

    void B_StmtPAINT(bool step, double x,double y, const std::string& paint,
                     int border=-1, const std::string& background = "")
    {
        if(border == -1) border = CurScreen->GetBGC(); // FIXME: Is this right?
        std::pair<int,int> coord = CurScreen->TranslateCoord(step,x,y);
        // FIXME: Place CurScreen->GFXcursor at coord
        // FIXME: Deal with background
        CurScreen->Paint(paint, border, {}/*back1*/, {}/*back2*/);
    }


//$TOKEN        PAINT
//$STATEMENT    [<STEP>] (N,N)?,n?,n

#include "macro/paint.hh"

    void B_StmtPAINT(bool step, double x,double y, int paint=-1,         int border=-1)
    {
        if(paint  == -1) paint = CurScreen->GetFGC();
        if(border == -1) border = CurScreen->GetBGC(); // FIXME: Is this right?
        std::pair<int,int> coord = CurScreen->TranslateCoord(step,x,y);
        // FIXME: Place CurScreen->GFXcursor at coord
        CurScreen->Paint(paint, border);
    }

