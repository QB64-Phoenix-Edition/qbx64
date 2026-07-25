//$TOKEN        INP
//$NUM_FUNCTION (N)

#include "macro/inp.hh"

//$TOKEN        OUT
//$STATEMENT    N,N

#include "macro/adlib_emu.hh"
#include "macro/screen.hh"
#include "macro/ioperm.hh"
#include "macro/tweakmode.hh"
#include "language/newimage.hh"
#include "language/screen.hh"

    void B_StmtOUT(int port, int value)
    {
        using namespace outp;
        switch(port)
        {
            case 0x3C8:
                palette_color_index=value;
                subindex=0;
                palette_value=0;
                return;
            case 0x3C9:
                palette_value |= ( (value&63) << (subindex*8) );
                if(++subindex >= 3)
                {
                    subindex=0;
                    CurScreen->SetPalette(palette_color_index++, palette_value);
                    palette_value=0;
                }
                return;

            case 0x3C2: case 0x3C3:
                // Possible tweak-mode hacks!
                // Permit them.
                return;
            case 0x3D4: index_3D4=value; return;
            case 0x3D5: std::fprintf(stderr, "3D5 write %02X, %02X\n", index_3D4,value);
                        if(index_3D4 == 0x13)
                        {
                            std::fprintf(stderr, "Changing to %dx%d mode\n", value*8, tweak_height); fflush(stderr);
                            B_StmtSCREEN(B_Func_NEWIMAGE( tweak_width=value*8, tweak_height, 13));
                            return;
                        }
                        if(index_3D4 == 0x12)
                        {
                            std::fprintf(stderr, "Changing to %dx%d mode\n", tweak_width, ((value+256)+1)/2); fflush(stderr);
                            B_StmtSCREEN(B_Func_NEWIMAGE( tweak_width, tweak_height=((value+256)+1)/2, 13));
                            return;
                        }
                        return;
            case 0x3C4: index_3C4=value; return;
            case 0x3C5: if(index_3C4==2) tweak_planes=value; return;

            case 0x388: case 0x389: case 0x38A: case 0x38B: // AdLib
                AdlibEmulator.Output(port&3, value);
                return;

            /* TODO: Add support for PIT to change the default 18.2 clockrate */
        }
        GetIOperm(port);
        outportb(port, value);
    }

//$TOKEN        WAIT
//$STATEMENT    N,N,n

#include "macro/inp.hh"

#include <sched.h> // for sched_yield()

    void B_StmtWAIT(int port, int andvalue, int xorvalue=0)
    {
        for(;;)
        {
            int value = (B_FuncINP(port) & andvalue) ^ xorvalue;
            if(value != 0) break;
            sched_yield();
        }
    }
