#include "macro/screen_graphics.hh"

    void B_StmtCOLOR(int fg,int bg=-1)
    {
        if(CurScreen->colormode == ColorMode::mono)
        {
            // In screen 1, the following exceptions apply:
            // fg means background
            // bg means palette
            CurScreen->SetBackgroundColor(fg);
            if(bg >= 0) switch(bg & 1)
            {
                case 0:
                    // set the following palettes:
                    //   1 = 2(green); 2 = 4(red); 3 = 6(yellow)
                    //FIXME
                    break;
                case 1:
                    // set the following palettes:
                    //   1 = 3(cyan); 2 = 5(magenta); 3=7(white)
                    //FIXME
                    break;
            }
            return;
        }
        if(fg != -1) CurScreen->SetForegroundColor(fg);
        if(bg != -1) CurScreen->SetBackgroundColor(bg);
    }
