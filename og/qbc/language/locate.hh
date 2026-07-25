//$TOKEN        LOCATE
//$STATEMENT    n,n,n,N,N

#include "macro/locate.hh"

    void B_StmtLOCATE(int row,int col,int c_vis,int c_start,int c_stop)
    {
        B_StmtLOCATE(row,col);
        if(c_vis != -1) CurScreen->SetCursorVisibility(c_vis);
        CurScreen->SetCursorSize(c_start, c_stop);
    }

//$TOKEN        LOCATE
//$STATEMENT    n,n,n

#include "macro/locate.hh"

    void B_StmtLOCATE(int row,int col,int c_vis)
    {
        B_StmtLOCATE(row,col);
        if(c_vis != -1) CurScreen->SetCursorVisibility(c_vis);
    }

//$TOKEN        LOCATE
//$STATEMENT    n,n

#include "macro/locate.hh"

//$TOKEN        LOCATE
//$STATEMENT    N

#include "macro/locate.hh"

//$TOKEN        LOCATE
//$STATEMENT    
//$NAME         ""
// LOCATE without parameters is a valid statement, that does nothing.
// We synthesize it as a string constant.
// In GCC, this produces the following warning: "statement has no effect"
