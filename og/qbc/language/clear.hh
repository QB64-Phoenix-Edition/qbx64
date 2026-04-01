//$TOKEN        CLEAR
//$STATEMENT    n?,n?,n
//$NAME         B_StmtCLEAR

#include "macro/gosubstack.hh"
#include "language/close.hh"

    template<bool insub>
    static void B_StmtCLEAR(int,int,int);

    void B_CLEAR(int /*ds_size*/,int,int /*ss_size*/, bool in_sub)
    {
        if(in_sub)
        {
            B_ERROR(5);
            // QuickBASIC throws "illegal function call"
            // if CLEAR called from inside a SUB. Not sure why.
        }

        // ds_size and ss_size are ignored.

        GosubStack.clear(); // Defined to do so in QB manual

        B_StmtCLOSE(); // Close all open files

        ON_ERROR_GOTO_NOWHERE();

        /* If within an error handler right now, do "resume next". */
        if(B_ERR_VALUE) B_Resume_Execute(0);
    }
