#include "macro/play.hh"

    void B_StmtPLAY_state(int state)
    {
        switch(state)
        {
            default: PlayMode = TrappingForgotten; break; // OFF
            case  1: PlayMode = TrappingActive; break; // ON
            case  0: PlayMode = TrappingQueued; break; // STOP
        }
        CheckPlayEventTrigger();
    }
