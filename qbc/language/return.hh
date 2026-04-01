//$TOKEN        RETURN
//$STATEMENT    L
//$NAME         B_RETURN_TO($1)

#include "macro/gosubpop.hh"


//$TOKEN        RETURN
//$STATEMENT    

#include "macro/gosubpop.hh"

#define B_StmtRETURN() do { EventReturn = B_GOSUB_Pop(); goto B_Return_Dispatch; } while(0)
