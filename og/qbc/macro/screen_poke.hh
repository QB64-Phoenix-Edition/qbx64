#include "macro/screen.hh"

void Screen::ScreenPOKE(int x,int y, bool colorflag, int value)
{
    if(graphicsmode)
    {
        SetPixel(x,y, value);
    }
    else
    {
        // TODO render into TextBuffer and possible terminal
    }
}
