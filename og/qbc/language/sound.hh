//$TOKEN        SOUND
//$STATEMENT    N,N

#include "macro/play.hh"

    /* BEEP, SOUND and PLAY are mutually exclusive. NOISE can be layered over any. */
    void B_StmtSOUND(int freq, int duration/*PIT ticks*/)
    {
        if(freq < 1 || freq > long(PITrate/2)) B_ERROR(5); // illegal function call
        // Note: For QBASIC, the lower limit is 37 and upper limit is 32767.
        // We are a bit more relaxed.

        sound_player.Generate(freq, duration * 65536);
        WaitSound();
    }
