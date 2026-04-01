//$TOKEN        _NEWIMAGE
//$NUM_FUNCTION (N,N?,N)
#include "macro/screen_graphics.hh"

    int B_Func_NEWIMAGE(int width, int height, int bpp=0)
    {
        std::shared_ptr<GraphicScreen> p = std::make_shared<GraphicScreen> ();

        unsigned cpmode, fc=0,bc=0;

        switch(bpp)
        {
            case 1: fc=3; bc=0; cpmode = CM_CGA | PM_EGA; break;
            case 2: fc=1; bc=0; cpmode = CM_Mono | PM_EGA; break;
            case 3: fc=1; bc=0; cpmode = CM_Mono | PM_Mono; break;
            case 4: fc=1; bc=0; cpmode = CM_Mono | PM_EGA; break;
            case 7: fc=15; bc=0; cpmode = CM_EGA | PM_EGA; break;
            case 8: fc=15; bc=0; cpmode = CM_EGA | PM_EGA; break;
            case 9: fc=15; bc=0; cpmode = CM_EGA | PM_EGA64; break;
            case 10: fc=3; bc=0; cpmode = CM_S10 | PM_S10; break;
            case 11: fc=1; bc=0; cpmode = CM_Mono | PM_VGA; break;
            case 12: fc=15; bc=0; cpmode = CM_EGA | PM_VGA; break;
            case 13: fc=15; bc=0; cpmode = CM_S13 | PM_VGA; break;
            case 256: fc=15; bc=0; cpmode = CM_S13 | PM_VGA; break;
            case 32:  fc=0xFFFFFF; bc=0; cpmode = CM_RGB32 | PM_Mono; break;
            default:
                B_ERROR(5); // Illegal function call
        }

        p->SetModeNumber(-1);
        p->SetGFXresolution(width, height, cpmode);
        p->SetPages(8);
        p->SetWinSize(std::pair<int,int> (width,height), false);
        p->SetColor(fc, bc);
        int screen_number = OtherScreens.begin()->first - 1;
        OtherScreens[screen_number] = p;
        return screen_number;
    }
