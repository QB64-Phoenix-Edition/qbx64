#include "macro/screen_view_and_window.hh"

    void B_StmtWINDOW(float x1, float y1, float x2, float y2)
    {
        CurScreen->gfx_window = { {x1,y1}, {x2,y2} };
        CurScreen->gfx_window_set = true;
        CurScreen->UpdateViewAndWindow();
    }
