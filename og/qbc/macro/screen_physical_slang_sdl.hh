#include <ioctl.h>
#include <termio.h>
#include <slang.h>
#include <csignal>
#include <cstdio>

#include "macro/screen_graphics.hh"
#include "language/sound.hh"

    #ifdef TCGETA
      struct   termio back;
      bool     used_locate = false;
      unsigned prev_term_color = 0xF0;
    #endif

    extern "C"
    {
        Screen* Tethered_Screen = nullptr;

        static void SlangUpdate(int)
        {
            SLtt_get_screen_size();
          #ifdef SIGWINCH
            struct winsize w;
            if(ioctl(2, TIOCGWINSZ, &w) >= 0 || ioctl(1, TIOCGWINSZ, &w) >= 0 || ioctl(0, TIOCGWINSZ, &w) >= 0)
            {
                // Resize the text&graphics buffer(s)
                for(auto& page: pages)
                {
                    std::vector<TextSlot> NewBuffer( w.ws_col * w.ws_row, TextSlot{fgc,bgc,' '} );
                    unsigned xlimit = std::min(TextDimensions.first,  (int)w.ws_col);
                    unsigned ylimit = std::min(TextDimensions.second, (int)w.ws_row);
                    for(unsigned y=0; y<ylimit; ++y)
                        for(unsigned x=0; x<xlimit; ++x)
                            NewBuffer[x + y*w.ws_col] = TextBuffer[x + y*TextDimensions.first];
                    TextBuffer = std::move(NewBuffer);
                    GraphicsBuffer.resize( (GraphicsDimensions.first  = w.ws_col * FontDimensions.first)
                                         * (GraphicsDimensions.second = w.ws_row * FontDimensions.second) );
                    if(view_print.second > w.ws_row)           view_print.second = w.ws_row;
                    if(view_print.first  > view_print.second)  view_print.first  = view_print.second;
                }
                TextDimensions = {w.ws_col, w.ws_row};
            }
            signal(SIGWINCH, SlangUpdate);
          #endif
        }
        static void SigIntHandler(int)
        {
            Tethered_Screen->Untether();
            signal(SIGINT, SIG_DFL);
            raise(SIGINT);
        }
      #ifdef SIGCONT
        static void SigContHandler(int)
        {
            if(Tethered_Screen)
            {
                Tethered_Screen->Untether();
                Tethered_Screen->Tether();
                if(Tethered_Screen->in_terminal)
                    SLsmg_touch_screen();
            }
            std::signal(SIGCONT, SigContHandler);
        }
      #endif
    }

    void Screen::ReconfigureAutomaticTerminal()
    {
        // Assume default geometry: 80x25
        ReconfigureTextOnly(80,25);
        // Set in_terminal flag.
        in_terminal = true;
    }

    void Screen::Tether()
    {
        if(in_terminal)
        {
          #ifdef SIGWINCH
            std::signal(SIGWINCH, SIG_DFL);
          #endif
            std::signal(SIGINT,  SigIntHandler);
          #ifdef SIGCONT
            std::signal(SIGCONT, SigContHandler);
          #endif

            SLsmg_Newline_Behavior = SLSMG_NEWLINE_MOVES;
            SLtt_enable_cursor_keys();

          #ifdef TCGETA
            ioctl(0, TCGETA, &back);
          #endif
            SLtt_get_terminfo();
            SLkp_init();
            SLang_init_tty(-1/*don't change intr*/, -1/*enable xon/xoff*/, 0);
            SLtty_set_suspend_state(1);

            static const char *const colours[16] =
            {
                "black","blue","green","cyan","red","magenta","brown","lightgray",
                "gray","brightblue","brightgreen","brightcyan",
                "brightred","brightmagenta","yellow","white"
            };
            for(unsigned b=0; b<16; ++b)
                for(unsigned f=0; f<16; ++f)
                    SLtt_set_color(b*16+f, NULL,
                        const_cast<char *>(colours[f]),
                        const_cast<char *>(colours[b]));
            SlangUpdate(0);

            std::printf("\33[6n"); std::fflush(stdout);
            while(std::getchar() != 27) {}
            if(std::getchar() == '[')
            {
                int y=0, x=0;
                for(;;) { int c = std::getchar(); if(c < '0' || c > '9') break; y=y*10+(c-'0'); }
                for(;;) { int c = std::getchar(); if(c < '0' || c > '9') break; x=x*10+(c-'0'); }
                if(x && y) SetCursorPos(x,y);
            }
        }
        else
        {
            SDL_Init(SDL_INIT_VIDEO);
            SDL_EnableUNICODE(1);
        }
        tethered = true;
        Tethered_Screen = this;
    }

    void Screen::Untether()
    {
        if(in_terminal)
        {
          #ifdef SIGWINCH
            std::signal(SIGWINCH, SIG_DFL);
          #endif
            SLang_reset_tty();
          #ifdef TCGETA
            ioctl(0, TCSETA, &back);
          #endif
        }
        else
        {
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }
        tethered = false;
        Tethered_Screen = nullptr;
    }

    std::pair<int,int> Screen::GetCursorPos()
    {
        if(in_terminal)
        {
            pages[visible_page].cursor_position = { SLsmg_get_column(), SLsmg_get_row() };
        }
        return pages[active_page].cursor_position;
    }

    void Screen::SetCursorPos(const std::pair<int,int>& pos)
    {
        if(pos.first < 1 || pos.first > TextDimensions.second
        || pos.second < view_print.first || pos.second > view_print.second) B_ERROR(5);

        pages[active_page].cursor_position = pos;

        if(in_terminal && active_page == visible_page)
        {
            SLsmg_refresh();
            SLtt_gotorc(pos.second, pos.first);
            used_locate = true;
        }
    }

    void Screen::SetCursorVisibility(bool visible)
    {
        if(cursor_visible != visible)
        {
            cursor_visible = visible;
            if(in_terminal)
            {
                // SLtt functions take effect immediately, no SLsmg_refresh needed
                SLtt_set_cursor_visibility(visible);
            }
        }
    }

    void RawTerminalFlushColor(unsigned fgc, unsigned bgc)
    {
        unsigned color = bgc*0x10 + fgc;
        if(color == prev_term_color) return;

        static const char swap[8] = {'0','4','2','6','1','5','3','7'};
        static char Buf[16] = "\33[";
        char *bufend = Buf+2, pp=0;
        #define addpp() do { if(pp) *bufend++ = ';'; pp=1; } while(0)
        if((color ^ prev_term_color) & 0x88)
        {
            prev_term_color = color ^ 0xFF;
            addpp(); *bufend++ = '0';
        }
        if((color & 0x08) && !(prev_color & 0x08)) { addpp(); *bufend++ = '1'; }
        if((color & 0x80) && !(prev_color & 0x80)) { addpp(); *bufend++ = '5'; }
        if((color & 0x07) != (prev_color & 0x07)) { addpp(); *bufend++ = '3'; *bufend++ = swap[color&7]; }
        if((color & 0x70) != (prev_color & 0x70)) { addpp(); *bufend++ = '4'; *bufend++ = swap[(color>>4)&7]; }
        #undef addpp
        *bufend = '\0';
        std::fwrite(Buf, 1, bufend-Buf, stdout);
        prev_color = color;
    }

    void Screen::OutS(const char* buffer, std::size_t nbytes)
    {
        auto& page = pages[active_page];

        if(in_terminal && active_page == visible_page)
        {
            SLsmg_set_color(bgc*0x10 + fgc);
        }

        for(; nbytes; --nbytes,++buffer)
            switch(*buffer)
            {
                case '\a': // beep
                {
                    B_StmtSOUND(400, 6); // Does WaitSound (pause), too
                    break;
                }
                case '\r': case '\n': // both do a cr+lf in QB
                {
                CRLF:
                    page.cursor_position.first = 1;
                    page.cursor_position.second += 1;
                    if(page.cursor_position.second > page.TextDimensions.second)
                    {
                        unsigned secondlast = page.TextDimensions.second-1;
                        // Scroll
                        if(in_terminal && active_page == visible_page)
                        {
                            for(int tgt_line = 1; tgt_line < page.TextDimensions.second; ++tgt_line)
                            {
                                int src_line = tgt_line + 1;
                                std::vector<SLsmg_Char_Type> line( page.TextDimensions.first );
                                SLsmg_gotorc(src_line, 1);
                                SLsmg_read_raw(&line[0], line.size());
                                SLsmg_gotorc(tgt_line, 1);
                                SLsmg_write_raw(&line[0], line.size());
                            }
                            if(!used_locate && *buffer < ' ')
                                std::fwrite("\r\n", 1, 2, std::stdout);
                        }
                        std::copy(page.TextBuffer.begin() + page.TextDimensions.first,
                                  page.TextBuffer.end(),
                                  page.TextBuffer.begin());
                        std::fill(page.TextBuffer.end() - page.TextDimensions.first,
                                  page.TextBuffer.end(),
                                  TextSlot{fgc,bgc,' '});
                        if(!in_terminal)
                        {
                            std::copy(
                                &page.GraphicsBuffer[(border + FontDimensions.second ) * stride],
                                &page.GraphicsBuffer[(border + FontDimensions.second*secondlast) * stride],
                                &page.GraphicsBuffer[border*stride] );

                            unsigned y1 = border + secondlast * FontDimensions.second;
                            for(unsigned y=0; y<FontDimensions.second; ++y)
                                std::fill(&page.GraphicsBuffer[border + y1*stride],
                                          &page.GraphicsBuffer[border + y1*stride + GraphicsDimensions.first],
                                          bgc);
                            AddModifiedRegion(0,0, GraphicsDimensions.first,GraphicsDimensions.second);
                        }
                    }
                    if(in_terminal && active_page == visible_page)
                    break;
                }
                case '\b':
                {
                    if(page.cursor_position.first > 1)
                    {
                        --page.cursor_position.first;
                        if(!used_locate && in_terminal && active_page == visible_page)
                            std::fputc('\b', std::stdout);
                    }
                    break;
                }
                case '\t':
                {
                    do { ++page.cursor_position.first; } while((page.cursor_position.first & 7) != 1);
                WrapCheck:
                    if(page.cursor_position.first > page.TextDimensions.first) goto CRLF;
                    break;
                }
                default:
                {
                    if(in_terminal && active_page == visible_page)
                    {
                        SLsmg_gotorc(page.cursor_position.second, page.cursor_position.first);
                        SLsmg_write_char(*buffer);
                        if(!used_locate)
                        {
                            RawTerminalFlushColor(fgc, bgc);
                            std::fputc(*buffer, std::stdout);
                        }
                    }
                    if(!in_terminal)
                        RenderGraphicsCharacter(fgc,bgc, *buffer, page.cursor_position.first, page.cursor_position.second, false);
                    ++page.cursor_position.first;
                    goto WrapCheck;
                }
            }

        if(in_terminal && active_page == visible_page)
        {
            if(!used_locate)
                std::fflush(stdout);
            else
            {
                SLsmg_refresh();
                SLtt_gotorc(page.cursor_position.second, page.cursor_position.first);
            }
        }
    }

    void Screen::ClearTextLine(int line)
    {
        auto& tb = pages[active_page].TextBuffer;
        for(int x = 1; x <= TextDimensions.second; ++x)
            tb[ line * TextDimensions.first + x] = TextSlot{fgc,bgc,' '};

        if(!in_terminal)
        {
            unsigned y1 = line * FontDimensions.second;
            for(unsigned y=0; y<FontDimensions.second; ++y)
                Hline(y1+y, 0, GraphicsDimensions.first-1, bgc);
        }
        if(is_tethered && in_terminal && active_page == visible_page)
        {
            SLsmg_gotorc(line,1);
            SLsmg_set_color(bgc*0x10 + fgc);
            SLsmg_erase_eol();
            SLsmg_gotorc(pages[active_page].cursor_position.second,
                         pages[active_page].cursor_position.first);
            SLsmg_refresh();
            used_locate = true;
        }
    }
