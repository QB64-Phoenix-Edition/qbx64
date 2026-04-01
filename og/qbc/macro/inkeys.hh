#include "macro/console_input_graphics.hh"
//#include "macro/screen_terminal.hh"

    std::string TerminalScreen::Inkeys(bool wait)
    {
        //static double last_timer = 0;
        ReRenderVpage();

        int wait_length = 0; // deciseconds
        /*if(time == last_timer)
            wait_length = 1;
        else
            last_timer = time;*/

        if(!wait && !SLang_input_pending(wait_length))
        {
            return "";
        }
        unsigned int key = SLang_getkey();
        switch(key)
        {
            case 'P'-64:
            case SL_KEY_UP: { static const char Buf[2] = {0,'H'}; return std::string(Buf,Buf+2); }
            case 'N'-64:
            case SL_KEY_DOWN: { static const char Buf[2] = {0,'P'}; return std::string(Buf,Buf+2); }
            case 'B'-64:
            case SL_KEY_LEFT: { static const char Buf[2] = {0,'K'}; return std::string(Buf,Buf+2); }
            case 'F'-64:
            case SL_KEY_RIGHT: { static const char Buf[2] = {0,'M'}; return std::string(Buf,Buf+2); }
            case 'U'-64:
            case SL_KEY_PPAGE: { static const char Buf[2] = {0,'I'}; return std::string(Buf,Buf+2); }
            case 'V'-64:
            case SL_KEY_NPAGE: { static const char Buf[2] = {0,'Q'}; return std::string(Buf,Buf+2); }
            case 'A'-64:
            case SL_KEY_HOME: { static const char Buf[2] = {0,'G'}; return std::string(Buf,Buf+2); }
            case 'E'-64:
            case SL_KEY_END: { static const char Buf[2] = {0,'O'}; return std::string(Buf,Buf+2); }
            case 'H'-64:
            case SL_KEY_BACKSPACE: { static const char Buf[1] = {8}; return std::string(Buf,Buf+1); }
            case '\r': case '\n':
            case SL_KEY_ENTER: { static const char Buf[1] = {13}; return std::string(Buf,Buf+1); }
            case '?'-64:
            case SL_KEY_DELETE: { static const char Buf[1] = {127}; return std::string(Buf,Buf+1); }

            /*
                R: insert?
                S: delete
                Q: pagedown
                G: home
                O: end
                I: pageup
            */
            default: if(key >= 256) key = '?';
        }
        return std::string(1, char(key));
    }

    std::string GraphicScreen::Inkeys(bool wait)
    {
        CheckInput();

        if(InputQueue.empty()) return {};

        auto val = std::move( InputQueue.front() );
        InputQueue.pop_front();

        return std::move(val);
    }
