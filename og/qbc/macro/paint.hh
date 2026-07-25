#include "macro/screen.hh"

    void Screen::FloodFill_Recurse(int x,int y, unsigned color,int edge, unsigned forbid_dirs=0)
    {
        const unsigned N=1, S=2, W=4, E=8;

        SetPixel(x,y, color);

        int up = y-1, down=y+1,
          left = x-1, right=x+1;

        /* FIXME: Verify whether this algorithm works as it should */
        if(left >= GFXview.first.first && !(forbid_dirs & W))
        {
            int lp = GetPixel(left,y);
            if(lp != edge)
                FloodFill_Recurse(left,y, color,edge, E);
        }
        if(right <= GFXview.second.first && !(forbid_dirs & E))
        {
            int lp = GetPixel(right,x);
            if(lp != edge)
                FloodFill_Recurse(right,y, color,edge, W);
        }
        if(up >= GFXview.first.second && !(forbid_dirs & S))
        {
            int lp = GetPixel(x,up);
            if(lp != edge && lp != color)
                FloodFill_Recurse(x,up, color,edge, S);
        }
        if(down <= GFXview.second.second && !(forbid_dirs & N))
        {
            int lp = GetPixel(x,down);
            if(lp != edge && lp != color)
                FloodFill_Recurse(x,down, color,edge, N);
        }
    }

    void Screen::Paint(unsigned color, int edge)
    {
        // Paints by the given color starting at GFXcursor.
        ValidateColor(color);
        ValidateColor(edge);

        int x = GFXcursor.first, y = GFXcursor.second;
        if(x < GFXview.first.first  || x > GFXview.second.first
        || y < GFXview.first.second || y > GFXview.second.second) return;

        if(GetPixel(x,y) == edge) return;
        FloodFill_Recurse(x,y, color,edge);
    }

    void Screen::Paint(const std::string& tile, int edge, int back1=-1, int back2=-1)
    {
        // Paints by the given pattern starting at GFXcursor.
        // For 1bpp modes, tile is 8 pixels wide. (Max: 8 pixels tall)
        // For 2bpp modes, tile is 4 pixels wide. (Max: 16 pixels tall)
        // For 4bpp modes, tile is 2 pixels wide. (Max: 32 pixels tall)
        // For 8bpp modes, tile is 1 pixels wide. (Max: 64 pixels tall)
        // It may consist of up to 64 bytes
        // FIXME: This does not match observation: in 4bpp, tile was repeated horizontally

        int x = GFXcursor.first, y = GFXcursor.second;
        if(x < GFXview.first.first  || x > GFXview.second.first
        || y < GFXview.first.second || y > GFXview.second.second) return;

        ValidateColor(edge);
        // TODO
    }
