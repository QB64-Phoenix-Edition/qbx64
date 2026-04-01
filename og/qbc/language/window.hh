//$TOKEN        WINDOW
//$STATEMENT    <SCREEN> (N,N)-(N,N)
//$NAME         B_StmtWINDOW($1,$4,$3,$2)
#include "macro/screen_window.hh"

//$TOKEN        WINDOW
//$STATEMENT    (N,N)-(N,N)
#include "macro/screen_window.hh"

//$TOKEN        WINDOW
//$STATEMENT    
#include "macro/screen_view_and_window.hh"

    void B_StmtWINDOW()
    {
        CurScreen->gfx_window_set = false;
        CurScreen->UpdateViewAndWindow();
    }
