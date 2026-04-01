//$TOKEN        COLOR
//$STATEMENT    n?,n?,N
#include "macro/screen_color.hh"
#include "macro/screen_bordercolor.hh"

    void B_StmtCOLOR(int fg,int bg,int border)
    {
        B_StmtCOLOR(fg,bg);
        if(border != -1) CurScreen->SetBorderColor(border);
    }

//$TOKEN        COLOR
//$STATEMENT    n?,n?
#include "macro/screen_color.hh"
