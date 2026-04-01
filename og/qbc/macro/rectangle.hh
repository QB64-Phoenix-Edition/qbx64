#include "macro/screen.hh"

    void Screen::Rectangle(int x1,int y1, int x2,int y2, unsigned color, int style)
    {
        if(style == -1)
        {
            if(x2 < x1) std::swap(x1,x2);
            if(y2 < y1) std::swap(y1,y2);
            if(x1 < GFXview.first.first) x1 = GFXview.first.first;
            if(x2 > GFXview.second.first) x2 = GFXview.second.first;
            if(y1 < GFXview.first.second) y1 = GFXview.first.second;
            if(y2 > GFXview.second.second) y2 = GFXview.second.second;

            Hline(x1,x2, y1, color);
            if(y2 > y1)
            {
                Hline(x1,x2, y2, color);
                if(y2 > y1+1)
                {
                    Vline(y1+1,y2-1, x1, color);
                    Vline(y1+1,y2-1, x2, color);
                }
            }
            return;
        }
        Line(x1,y1, x2,y1, color,style);
        Line(x1,y2, x2,y2, color,style);
        Line(x1,y1, x1,y2, color,style);
        Line(x2,y1, x2,y2, color,style);
    }
