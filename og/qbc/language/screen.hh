//$TOKEN        SCREEN
//$NUM_FUNCTION (N,N?,N)

#include "macro/screen.hh"

    int B_FuncSCREEN(int y,int x, int colorflag=0)
    {
        std::pair<int,int> chr = CurScreen->ReadScreen(x,y);
        if(colorflag)
            return chr.second;
        return chr.first;
    }

//$TOKEN        SCREEN
//$STATEMENT    n?,n?,n?,n

#include "macro/screen.hh"

    void B_StmtSCREEN(int mode,int color=-1,int apage=-1,int vpage=-1)
    {
        color=color; // We ignore the color parameter.

        if(mode < 0)
        {
            auto i = OtherScreens.find(mode);
            if(i == OtherScreens.end()) B_ERROR(5); // Illegal function call
            CurScreen = i->second;
            return;
        }

        /*
         SCREEN GWIDTH TWIDTH   ATTRIBUTES  PALETTE   PAGES
         0              40x25   16,16,16    64        8
         0              40x43   16,16,16    64        8
         0              40x50   16,16,16    64        8
         0              80x25   16,16,16    64        8
         0              80x43   16,16,16    64        8
         0              80x50   16,16,16    64        8

         1      320x200 40x25   4,4         16        1
         2      640x200 80x25   2,2         16        1
         3      720x348 80x25   1,1         -         2
         4      640x400 80x25   16,1        -         1
         7      320x200 40x25   16,16       16        8
         8      640x200 80x25   16,16       16        4

         9      640x350 80x25   16,16       64        2
         9      640x350 80x43   16,16       64        2

         10     640x350 80x25   4,4         9         2
         10     640x350 80x43   4,4         9         2

         11     640x480 80x30   2,2         262144    1
         11     640x480 80x60   2,2         262144    1

         12     640x480 80x30   16,16       262144    1
         12     640x480 80x60   16,16       262144    1

         13     320x200 40x25   256,256     262144    1
        */

        std::pair<int,int> oldwidth = CurScreen->GetWinSize();

        if(mode == 0)
        {
            if(!dynamic_cast<TerminalScreen*>(CurScreen.get()))
            {
                std::shared_ptr<TerminalScreen> p = std::make_shared<TerminalScreen> ();
                p->SetPages(8);
                OtherScreens[0] = CurScreen = p;
            }
        }
        else
        {
            int w=0, h=0; // text dimensions
            int xs=0, ys=0;   // gfx dimensions
            int fc=0, bc=0;   // default colors
            int cm=0, pm=0;   // color mode, palette mode
            int p=0; // pages

            unsigned cpmode = 0;

            switch(mode)
            {
                case 1:
                    // pal: 0x00,0x3B,0x3D,0x3F
                    w=40; h=25; xs=320; ys=200; fc=3; bc=0; p=1; cpmode = CM_CGA | PM_EGA; break;
                case 2:
                    // pal: 0x00,0x3F
                    w=80; h=25; xs=640; ys=200; fc=1; bc=0; p=1; cpmode = CM_Mono | PM_EGA; break;
                case 3:
                    w=80; h=25; xs=720; ys=348; fc=1; bc=0; p=2; cpmode = CM_Mono | PM_Mono; break;
                case 4:
                    w=80; h=25; xs=640; ys=400; fc=1; bc=0; p=1; cpmode = CM_Mono | PM_EGA; break;
                case 7:
                    w=40; h=25; xs=320; ys=200; fc=15;bc=0; p=8; cpmode = CM_EGA | PM_EGA; break;
                case 8:
                    w=80; h=25; xs=640; ys=200; fc=15;bc=0; p=4; cpmode = CM_EGA | PM_EGA; break;
                case 9:
                    // color mapping: 0123 -> 0145
                    w=80; h=25; xs=640; ys=350; fc=15;bc=0; p=2; cpmode = CM_EGA | PM_EGA64; break;
                case 10:
                    // pal: 0,8,0,0,24,24,0,0,0,8,0,0,0,24,0,0
                    // color mapping: 0123 -> 0145
                    w=80; h=25; xs=640; ys=350; fc=3; bc=0; p=2; cpmode = CM_S10 | PM_S10; break;
                case 11:
                    // pal: 0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,0
                    w=80; h=30; xs=640; ys=480; fc=1; bc=0; p=1; cpmode = CM_Mono | PM_VGA; break;
                case 12:
                    // pal: 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16
                    w=80; h=30; xs=640; ys=480; fc=15;bc=0; p=1; cpmode = CM_EGA | PM_VGA; break;
                case 13:
                    // pal: 256 colors
                    w=40; h=25; xs=320; ys=200; fc=15;bc=0; p=1; cpmode = CM_S13 | PM_VGA; break;
                default:
                    B_ERROR(5); // Illegal function call
            }

            GraphicScreen* gfx = dynamic_cast<GraphicScreen*>(CurScreen.get());
            if(!gfx)
            {
                std::shared_ptr<GraphicScreen> p = std::make_shared<GraphicScreen> ();
                OtherScreens[0] = CurScreen = p;
                gfx = p.get();
            }
            gfx->SetModeNumber(mode);
            gfx->SetGFXresolution(xs,ys, cpmode);
            gfx->SetPages(p);
            gfx->SetWinSize(std::pair<int,int>(w,h), false);
            gfx->SetColor(fc,bc);
        }

        CurScreen->SetWinSize(oldwidth, true); // try to approximate the same size
        if(apage >= 0) CurScreen->SetAPage(apage);
        if(vpage >= 0) CurScreen->SetVPage(vpage);
    }
