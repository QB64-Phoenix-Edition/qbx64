#include <memory> // shared_ptr
#include <utility> // pair

    enum class ColorMode
    {
        mono,  // Mono:      0..1   colors
        CGA,   // CGA:       0..3   colors
        EGA,   // EGA:       0..15  colors
        S10,   // Screen 10: 0..3   colors (off, on, blink, bright)
        S13,   // Screen 13: 0..255 colors
        RGB32, // RGB32 modes
    };

    class Screen
    {
    public:
        Screen() {}
        ~Screen() {}

        // Configure the screen to render to the current terminal.
        // The screen will automatically resize itself to accommocate the current terminal.
        // If terminal support is not available (e.g. Slang is not installed),
        // ReconfigureTextOnly(80,25) will be called instead.
        void ReconfigureAutomaticTerminal() { in_terminal = true; }

        // Configure the screen to render text. Will basically set a graphics mode with text-only support.
        void ReconfigureTextOnly(unsigned width, unsigned height); // always EGA mode

        // Configure the screen to render text and graphics.
        void ReconfigureGraphics(unsigned width, unsigned height,
                                 unsigned fontwidth, unsigned fontheight,
                                 unsigned borderwidth,
                                 ColorMode mode);

        // Attach the abstract window to the physical output device
        void Tether();

        // Detach the abstract window to the physical output device
        // When the window is undethered, all updates will be saved
        // in the GraphicsBuffer but not shown on any physical device.
        void Untether();

        void SetForegroundColor(int c) { fgc = VerifyColor(c); }
        void SetBackgroundColor(int c) { bgc = VerifyColor(c); }
        void SetBorderColor(int c);
        inline int GetForegroundColor() const { return fgc; }
        inline int GetBackgroundColor() const { return bgc; }

        std::pair<int,int> GetCursorPos();
        void SetCursorPos(const std::pair<int,int>& );
        void SetCursorVisibility(bool visible);
        void SetCursorSize(int start, int stop) { cursor_type = {start,stop}; }
        void OutS(const char* buffer, std::size_t nbytes);
        void ScreenPOKE(int x,int y, bool colorflag, int value);

        // DOS-compatible keyboard input.
        std::string Inkeys(bool wait) { return ""; }

        // Scancode input.
        int RawInput() { return 0; }

        void ClearTextLine(int line);

        void SetPalette(int /*index */, int /*color */) {}

        // Graphics primitives: None of these do any bound checking. They do validate the color though.
        // They also do not do window translation.
        void Hline(int /*y*/, int /*x1*/,int /*x2*/, int /*color*/); // x1 <= x2
        void Vline(int /*x*/, int /*y1*/,int /*y2*/, int /*color*/); // y1 <= y2
        void SetPixel(int /*x*/,int /*y*/, int /*color*/);
        int GetPixel(int /*x*/,int /*y*/);
        void GraphicsQueueFlush();

        void SetGFXview(const std::pair<std::pair<int,int>, std::pair<int,int> >&);

        std::pair<int,int> GetViewPrint() const { return view_print; }
        const std::pair<std::pair<int,int>, std::pair<int,int> >& GetGFXview() const { return gfx_view; }

    private:
        int VerifyColor(int c)
        {
            if(unlikely(c < 0) || (!Palette.empty() && c >= Palette.size())) B_ERROR(5);
            return c;
        }
        void RenderGraphicsCharacter(int forecolor, int backcolor, int chr, int x,int y, bool with_cursor);
        void AddModifiedRegion(int x1,int y1, int width,int height);

    public:
        void UpdateViewAndWindow();

        template<typename T1,typename T2>
        std::pair<int,int> TranslateCoord(T1 x,T2 y);

        template<typename T1,typename T2>
        std::pair<int,int> TranslateCoord(bool step, T1 x,T2 y);
    public:
        struct TextSlot { uint_least32_t f, b; unsigned char ch; };

        struct Page
        {
            std::pair<int,int> cursor_position;
            std::vector<TextSlot> TextBuffer;
            std::vector<uint_least32_t> GraphicsBuffer;
        };
        std::vector<Page> pages;

        std::pair< std::pair<int,int>,     std::pair<int,int>     > gfx_view;
        std::pair< std::pair<float,float>, std::pair<float,float> > gfx_window;
        std::pair<int, int> cursor_type, view_print;
        std::pair<float,float> last_coord;

        bool gfx_window_set  = false; // Has WINDOW been set?
        bool gfx_view_screen = false; // Was the last VIEW a VIEW SCREEN?
        std::pair<float,float> gfx_coordinate_mul, gfx_coordinate_add;
        bool gfx_coordinate_transformation_needed = false;

        bool tethered = false, graphicsmode = false, in_terminal = false;
        bool cursor_visible = true;

        std::vector<uint_least32_t> Palette;
        std::pair<int,int> TextDimensions, FontDimensions, GraphicsDimensions;

        ColorMode colormode = ColorMode::EGA;
        const unsigned char* font = nullptr;
        unsigned border, stride; // border width, line width including border
        unsigned fgc, bgc;  // colors
        unsigned active_page, visible_page;
    };

    std::shared_ptr<Screen> CurScreen = nullptr;
