//$TOKEN        RETURN

#include "macro/gosubstack.hh"

    void* B_GOSUB_Pop()
    {
        if(GosubStack.empty()) B_ERROR(3); /* RETURN WITHOUT GOSUB */

        void* ret = GosubStack.back();
        GosubStack.pop_back();
        return ret;
    }

    #define B_RETURN_TO(label) { B_GOSUB_Pop(); goto label; }
    // ^ This macro must exist, because it is used in gosub-case (ON expr GOSUB).
