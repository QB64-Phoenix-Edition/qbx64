//$TOKEN        POS
//$NUM_FUNCTION (N)

#include "macro/screen.hh"

    // Note: POS() always returns the cursor position for screen,
    //       even when STDOUT is redirected.
    //       It is not the same as GET_STDOUT().GetXpos(),
    //       i.e. not parallel to LPOS()
    int B_FuncPOS(int=0)
    {
        std::pair<int,int> pos = CurScreen->GetCursorPos();
        return pos.first;
    }
