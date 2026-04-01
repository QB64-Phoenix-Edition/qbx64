//$TOKEN        NOISE
//$STATEMENT    n,n,n

#include "macro/sn76496.hh"

    /* Noise modes: 0..3 = periodic noise
     *              4..7 = white noise
     *              0,4: pitch = something
     *              1,5: pitch = something*2
     *              2,6: pitch = something*4
     *              3,7: pitch = playchannel[2].pitch
     */
    /* BEEP, SOUND and PLAY are mutually exclusive. NOISE can be layered over any. */
    void B_StmtNOISE(int mode/*0..7*/, int volume/*0..15*/, int duration/*PIT ticks*/)
    {
        noise_player.GenerateNoise(mode, volume, duration * 65536);
        // Don't WaitSound() here, it's supposed to be queued.
    }
