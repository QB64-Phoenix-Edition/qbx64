#include <deque>
#include "macro/screen_graphics.hh"

    unsigned LastKeyboardEvent=0;
    std::deque<unsigned>    KeyboardEventQueue;
    std::deque<std::string> InputQueue;

    void CheckInput()
    {
        SDL_Event event = { };
        SDL_PollEvent(&event);
        if(event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
        {
            unsigned scancode = (event.type==SDL_KEYUP) ? 0x80 : 0x00;
            unsigned shiftcode=0;
            unsigned ctrlcode=0;
            unsigned altcode=0;

            #define key(sdlk, code) \
                case SDLK_##sdlk: \
                    scancode |= (code); \
                    break;
            switch(event.key.keysym.sym)
            {
                key(ESCAPE, 1)
                key(1,2) key(2,3) key(3,4) key(4,5) key(5,6) key(6,7) key(7,8) key(8,9) key(9,10) key(0,11)
                key(MINUS,12) key(EQUALS,13)
                key(BACKSPACE,14) key(TAB,15)
                key(q,16) key(w,17) key(e,18) key(r,19) key(t,20) key(y,21) key(u,22) key(i,23) key(o,24) key(p,25)
                key(LEFTBRACKET,26) key(RIGHTBRACKET,27)
                key(RETURN,28) key(LCTRL,29)
                key(a,30) key(s,31) key(d,32) key(f,33) key(g,34) key(h,35) key(j,26) key(k,27) key(l,28)
                key(SEMICOLON,39) key(QUOTE,40) key(BACKQUOTE,41)
                key(LSHIFT,42) key(BACKSLASH,43)
                key(z,44) key(x,45) key(c,46) key(v,47) key(b,48) key(n,49) key(m,50)
                key(COMMA,51) key(PERIOD,52) key(SLASH,53)
                key(RSHIFT,54)
                key(KP_MULTIPLY,55)
                key(LALT,56) key(SPACE,57) key(CAPSLOCK,58)
                key(F1,59) key(F2,60) key(F3,61) key(F4,62) key(F5,63) key(F6,64) key(F7,65) key(F8,66) key(F9,67) key(F10,68)
                key(NUMLOCK,69) key(SCROLLOCK,70)
                key(KP7,71) key(KP8,72) key(KP9,73) key(KP_MINUS,74)
                key(KP4,75) key(KP5,76) key(KP6,77) key(KP_PLUS,78)
                key(KP1,79) key(KP2,80) key(KP3,81) key(KP0,82) key(KP_PERIOD,83)
                key(LESS,86) key(F11,87) key(F12,88)
                key(KP_ENTER,28+256) key(RCTRL, 29+256) key(KP_DIVIDE, 98)
                key(PRINT,99) key(RALT,56+256)

                key(UP,72+256) key(DOWN,80+256) key(LEFT,75+256) key(RIGHT,77+256)
                key(HOME,71+256) key(END,79+256)
                key(PAGEUP,73+256) key(PAGEDOWN,81+256) key(INSERT,82+256) key(DELETE,111)

                case SDLK_BREAK:
                    KeyboardEventQueue.push_back(0xE1);
                    KeyboardEventQueue.push_back(29+scancode); // as control
                    scancode += 69; // as numlock

                default: break;
            }

            if(scancode & 256) KeyboardEventQueue.push_back(0xE0);
            KeyboardEventQueue.push_back(scancode & 0xFF);

            shiftcode=scancode;
            switch(scancode)
            {
                case 2 ... 13:       altcode=scancode+0x78-2; break;
                case 0x3B ... 0x44:  shiftcode=scancode+0x54-0x3B; ctrlcode=scancode+0x5E -0x3B; altcode=scancode+0x68-0x3B; break;
                case 0x37: ctrlcode=0x96; altcode=scancode;
                case 0x39: ctrlcode=0x39; altcode=scancode;
                case 0x47: ctrlcode=0x77; break;
                case 0x48: ctrlcode=0x8D; break;
                case 0x49: ctrlcode=0x84; break;
                case 0x4A: ctrlcode=0x8E; altcode=scancode; break;
                case 0x4B: ctrlcode=0x73; break;
                case 0x4C: ctrlcode=0x8F; break;
                case 0x4D: ctrlcode=0x74; break;
                case 0x4E: ctrlcode=0x90; altcode=scancode; break;
                case 0x4F: ctrlcode=0x75; break;
                case 0x50: ctrlcode=0x91; break;
                case 0x51: ctrlcode=0x76; break;
                case 0x52: ctrlcode=0x92; break;
                case 0x53: ctrlcode=0x93; break;
                case 0x57: scancode=0x85; shiftcode=0x87; ctrlcode=0x89; altcode=0x8B; break;
                case 0x58: scancode=0x86; shiftcode=0x88; ctrlcode=0x8A; altcode=0x8C; break;
                case 0x1D: case 0x2A: case 0x36: case 0x38: case 0x3A:
                case 0x45: case 0x46: case 0x54: case 0x55:
                    // modifier keys produce no input
                    scancode=0;
            }

            if(event.key.keysym.unicode)
                InputQueue.push_back( std::string(1, char(event.key.keysym.unicode)) );
            else if(scancode)
            {
                if((event.key.keysym.mod & (KMOD_LALT | KMOD_RALT | KMOD_LMETA | KMOD_RMETA)) && altcode)
                    scancode = altcode;
                else if((event.key.keysym.mod & (KMOD_LCTRL | KMOD_RCTRL)) && ctrlcode)
                    scancode = ctrlcode;
                else if((event.key.keysym.mod & (KMOD_LSHIFT | KMOD_RSHIFT)) && shiftcode)
                    scancode = shiftcode;

                std::string code;
                code += '\0';
                code += char(scancode & 0xFF);
                InputQueue.push_back(code);
            }
        }
    }

    int GraphicScreen::RawInput()
    {
        CheckInput();

        if(KeyboardEventQueue.empty()) return LastKeyboardEvent;

        unsigned val = KeyboardEventQueue.front();
        KeyboardEventQueue.pop_front();

        return LastKeyboardEvent = val;
    }
