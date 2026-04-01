//$TOKEN        BEEP
//$STATEMENT    

#include "macro/consolestream.hh"

    void B_StmtBEEP()
    {
        // Should we maybe instead PRINT CHR$(7); ?
        char beep = '\a';
        // Always write to physical console,
        // rather than to whatever stdout is redirected.
        cons.Write(&beep, 1);
    }
