//$TOKEN        VIEW
//$STATEMENT    <PRINT> N <TO> N
//$NAME         B_StmtVIEW_PRINT($1,$2)

#include "macro/screen.hh"

    void B_StmtVIEW_PRINT(int y1,int y2)
    {
        if(y2 < y1 || y1 < 1 || y2 > CurScreen->GetTextScreenSize().second) B_ERROR(5);
        CurScreen->view_print = {y1,y2};
        CurScreen->SetCursorPos(1, y1);
    }

//$TOKEN        VIEW
//$STATEMENT    <PRINT>
//$NAME         B_StmtVIEW_PRINT()

#include "macro/screen.hh"

    void B_StmtVIEW_PRINT()
    {
        CurScreen->view_print = {1, CurScreen->TextDimensions.second};
        CurScreen->SetCursorPos(1, y1);
    }

//$TOKEN        VIEW
//$STATEMENT    <SCREEN> (N,N)-(N,N)?,n?,n
//$NAME         B_StmtVIEW(true, $1,$2, $3,$4, $5,$6)

#include "macro/screen_view.hh"


//$TOKEN        VIEW
//$STATEMENT    (N,N)-(N,N)?,n?,n
//$NAME         B_StmtVIEW(false, $1,$2, $3,$4, $5,$6)

#include "macro/screen_view.hh"

//$TOKEN        VIEW
//$STATEMENT    
//$NAME         B_StmtVIEW()
#include "macro/screen_view_and_window.hh"

    // VIEW without parameters: reset view to the entire screen
    void B_StmtVIEW()
    {
        CurScreen->gfx_view   = { {0,0}, {CurScreen->GraphicsDimensions.first-1,
                                          CurScreen->GraphicsDimensions.second-1} };
        CurScreen->UpdateViewAndWindow();
    }
