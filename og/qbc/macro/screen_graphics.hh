#include "macro/screen.hh"
#include "macro/font8x8.hh"
#include "macro/font8x14.hh"
#include "macro/font8x16.hh"

    void Screen::ReconfigureTextOnly(unsigned width, unsigned height)
    {
        unsigned fontheight = 16;
        if(height >  25) fontheight = 14;
        if(height >= 43) fontheight = 8;
        unsigned fontwidth = 9;
        if(width == 40 || height == 43) fontwidth = 8;
        ReconfigureGraphics(width*fontwidth, height*fontheight, fontwidth,fontheight, 4, ColorMode::EGA);
        graphicsmode = false;
    }

    void Screen::ReconfigureGraphics(
        unsigned width,unsigned height,
        unsigned fontwidth,unsigned fontheight,
        unsigned borderwidth,
        ColorMode mode)
    {
        unsigned num_pages = 8;

        in_terminal = false;
        pages.resize(num_pages);

        GraphicsDimensions = {width,height};
        border = borderwidth;
        stride = GraphicsDimensions.first + border*2;
        graphicsmode = true;

        fgc = 7;
        bgc = 0;
        TextDimensions = {width/fontwidth, height/fontheight};
        FontDimensions = {fontwidth, fontheight};
        active_page = visible_page = 0;

        view_print = {1, TextDimensions.second};

        gfx_view        = { {0,0}, {GraphicsDimensions.first-1, GraphicsDimensions.second-1} };
        gfx_window_set  = false;
        gfx_view_screen = false;
        gfx_coordinate_transformation_needed = false;

        colormode = mode;

        switch(mode)
        {
            #define V(n) ((0x##n & 0xF) * 0x11 + (0x##n & 0xF0) * 0x110 + (0x##n & 0xF00) * 0x1100)
            case ColorMode::mono: Palette = { V(000),V(FFF) }; fgc = 1; break;
            case ColorMode::CGA:  Palette = { V(000),V(0AA),V(A0A),V(AAA)} ; fgc = 3; break;
            case ColorMode::EGA:  Palette = { V(000),V(00A),V(0A0),V(0AA),V(A00),V(A0A),V(A5A),V(AAA),
                                              V(555),V(55F),V(5F5),V(5FF),V(F55),V(F5F),V(F5F),V(FFF) }; break;
            case ColorMode::S10:  Palette = { V(000),V(CCC),V(CCC),V(FFF) }; fgc = 1; break;
            case ColorMode::S13:  Palette = { V(000),V(00A),V(0A0),V(0AA),V(A00),V(A0A),V(A5A),V(AAA),
                                              V(555),V(55F),V(5F5),V(5FF),V(F55),V(F5F),V(F5F),V(FFF) };
            #undef V
                Palette.resize(256);
                for(unsigned n=0; n<16; ++n) Palette[n+16] = (n*255/15) * 0x010101;
                for(unsigned n=32, lightness=0; lightness<3; ++lightness)
                    for(unsigned whiteness=0; whiteness<3; ++whiteness)
                        for(unsigned hue=0; hue<24; ++hue, +n)
                        {
                            static const double whitelevels[3] = { 0x00/63.0, 0x1F/63.0, 0x2D/63.0 };
                            static const double lightlevels[3] = { 0x3F/63.0, 0x1C/63.0, 0x10/63.0 };
                            double white = whitelevels[whiteness], light = lightlevels[lightness];

                            static const unsigned char shifts[24] =
                                { 0,1,2,3, 4,4,4,4, 4,4,4,4,
                                  4,3,2,1, 0,0,0,0, 0,0,0,0 };

                            double rshift = (shifts[(hue+0) %24] * (1-white) + 4 * white) * light;
                            double gshift = (shifts[(hue+16)%24] * (1-white) + 4 * white) * light;
                            double bshift = (shifts[(hue+8) %24] * (1-white) + 4 * white) * light;

                            Palette[n] = (int)(rshift * 255 / 4.0 + 0.5) * 0x010000
                                       + (int)(rshift * 255 / 4.0 + 0.5) * 0x0100
                                       + (int)(rshift * 255 / 4.0 + 0.5) * 0x01;
                        }
                break;
            case ColorMode::RGB32:
                Palette.clear();
        }

        for(auto& page: pages)
        {
            page.GraphicsBuffer.clear();
            page.GraphicsBuffer.resize( (width+borderwidth*2) * (height+borderwidth*2) );
            page.TextBuffer.clear();
            page.TextBuffer.resize(TextDimensions.first * TextDimensions.second, TextSlot{fgc,bgc,' '});
            page.cursor_position = {1,1};
        }

        switch(fontheight)
        {
            case  8: font = vga8x8;  cursor_type = { 6, 7}; break;
            case 14: font = vga8x14; cursor_type = {13,14}; break;
            default:
            case 16: font = vga8x16; cursor_type = {12,14}; break;
        }
    }

    void Screen::RenderGraphicsCharacter(int forecolor, int backcolor, int chr, int x,int y, bool with_cursor)
    {
        if(unlikely(!font) || unlikely(!graphicsmode)) return;
        auto& gp = pages[active_page].GraphicsBuffer;

        x *= FontDimensions.first;
        y *= FontDimensions.second;
        const unsigned char* cell = font + (chr & 0xFF) * FontDimensions.second;

        for(int yp=0; yp<FontDimensions.second; ++yp)
        {
            auto* tgt = &gp[ (y+yp+border) * stride + (x+border) ];

            unsigned byte = cell[yp] << 8;
            // VGA-style duplicating of 9th column from 8th
            if(chr >= 0xC0 && chr < 0xE0 && (byte & 0x100)) byte |= 0x80;

            if(with_cursor)
            {
                if(graphicsmode) byte ^= 0xFF00;
                else if(yp >= cursor_type.first && yp < cursor_type.second) byte |= 0xFF00;
            }
            for(int xp=0; xp<FontDimensions.first; ++xp)
                tgt[xp] = (byte & (0x8000u >> xp)) ? forecolor : backcolor;
        }
        AddModifiedRegion(x,y, FontDimensions.first,FontDimensions.second);
    }

    void Screen::Hline(int y,int x1,int x2, int color)
    {
        auto& gp = pages[active_page].GraphicsBuffer;
        color = VerifyColor(color);
        auto* tgt = &gp[ (y+border) * stride + border ];
        while(x1 <= x2)
            tgt[x1++] = color;

        AddModifiedRegion(x1,y, x2-x1+1,1);
    }

    void Screen::Vline(int x,int y1,int y2, int color)
    {
        auto& gp = pages[active_page].GraphicsBuffer;
        color = VerifyColor(color);
        auto* tgt = &gp[ (y1+border) * stride + (x+border) ];
        while(y1 <= y2)
        {
            *tgt = color;
            ++y1;
            tgt += stride;
        }

        AddModifiedRegion(x,y1, 1,y2-y1+1);
    }

    void Screen::SetPixel(int x,int y, int color)
    {
        auto& gp = pages[active_page].GraphicsBuffer;
        gp[ (y+border) * stride + (x+border) ] = VerifyColor(color);

        AddModifiedRegion(x,y, 1,1);
    }

    int Screen::GetPixel(int x,int y)
    {
        auto& gp = pages[active_page].GraphicsBuffer;
        return gp[ (y+border) * stride + (x+border) ];
    }


    template<typename T1,typename T2>
    std::pair<int,int> Screen::TranslateCoord(T1 x,T2 y)
    {
        if(!graphicsmode) B_ERROR(5);
        CurScreen->last_coord = std::pair<float,float> {x,y};

        if(likely(!gfx_coordinate_transformation_needed))
            return std::pair<int,int> (x, y);

        return std::pair<int,int> (x * gfx_coordinate_mul.first  + gfx_coordinate_add.first,
                                   y * gfx_coordinate_mul.second + gfx_coordinate_add.second);
    }

    template<typename T1,typename T2>
    std::pair<int,int> Screen::TranslateCoord(bool step, T1 x,T2 y)
    {
        if(unlikely(step))
            return TranslateCoord(x + CurScreen->last_coord.first, y + CurScreen->last_coord.second);
        return TranslateCoord(x,y);
    }
