#include <algorithm> // std::swap
#include "macro/screen_view_and_window.hh"

    void B_StmtVIEW(bool screen, int x1,int y1, int x2,int y2, int color,int border)
    {
        auto& s = *CurScreen;
        const auto& dims = s.GraphicsDimensions;

        if(y2 < y1) std::swap(y1,y2);
        if(x2 < x1) std::swap(x1,x2);
        if(x1==x2 || y1==y2 || x1<0 || y1<0 || x2>=dims.first || y2>=dims.second || !s.graphicsmode) B_ERROR(5);
        s.gfx_view        = { {x1,y1}, {x2,y2} };
        s.gfx_view_screen = s.screen;

        if(color != -1)
        {
            // Fill the viewport with color
            for(int y=y1; y<=y2; ++y)
                s.Hline(y, x1,x2, color);
        }
        if(border != -1)
        {
            // Draw borders around the viewport
            int vx1 = x1-1, vx2 = x2+1;
            if(vx1 < 0) ++vx1;
            if(vx2 >= dims.second) --vx2;
            if(vx2 >= vx1)
            {
                if(y1 > 0)             s.Hline(y1-1, vx1,vx2, border);
                if(y2+1 < dims.second) s.Hline(y2+1, vx1,vx2, border);
            }
            if(y2 >= y1)
            {
                if(x1 > 0)             s.Vline(x1-1, y1,y2, border);
                if(x2+1 < dims.second) s.Vline(x2+1, y1,y2, border);
            }
        }

        CurScreen->UpdateViewAndWindow();
    }
