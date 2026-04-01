#include "macro/printstreambase.hh"
#include "macro/inputstreambase.hh"
#include "macro/screen.hh"
#include "macro/inkeys.hh"

    /* Console I/O */
    class QbConsoleStream: public PrintStreamBase, public InputStreamBase
    {
        std::string InputLineBuffer;
        unsigned InputLineBufferPos;
    public:
        QbConsoleStream() : PrintStreamBase(), InputStreamBase() { }

        virtual unsigned GetXpos() const
        {
            std::pair<int,int> pos = CurScreen->GetCursorPos();
            return pos.first;
        }
        virtual unsigned GetXsize() const
        {
            std::pair<int,int> pos = CurScreen->GetWinSize();
            return pos.first;
        }
        virtual void SetXsize(unsigned)
        {
            // Does nothing
        }
        virtual void DoCRLF()
        {
            GFX_OutS("\r", 1);
        }
        virtual void Write(const void* buf, std::size_t n)
        {
            GFX_OutS( (const char*) buf, n);
        }

        virtual void ReadLine(std::string& target)
        {
            target = "";
            std::size_t strpos = 0;
            int curspos = GetXpos();
            bool insertmode = true;
            for(;;)
            {
                std::string inkey = B_FuncINKEY_S(true);
                if(inkey == "\n" || inkey == "\r") break;
                if(inkey[0] == '\0')
                    switch(inkey[1])
                    {
                        case 'K': // left
                            if(strpos > 0) { --strpos; --curspos; goto relocate; }
                            break;
                        case 'M': // right
                            if(strpos < target.size())
                                           { ++strpos; ++curspos; goto relocate; }
                            break;
                        case 'O': // end
                            curspos += target.size() - strpos;
                            strpos = target.size(); goto relocate;
                        case 'Q': // home
                            curspos -= strpos; strpos = 0; goto relocate;
                        default: continue;
                    }
                else if(inkey.size() == 1)
                    switch(inkey[0])
                    {
                        case 8: // backspace
                            if(strpos > 0)
                                { target.erase(--strpos, 1); --curspos;
                                  SetXpos(curspos);
                                  GFX_OutS(&target[strpos], target.size()-strpos);
                                  GFX_OutS(" ", 1);
                                  goto relocate;
                                }
                            continue;
                    }

                target.insert(strpos, inkey);

                GFX_OutS(&target[strpos], target.size()-strpos);

                if(insertmode)
                {
                    strpos += inkey.size();
                    curspos += inkey.size();
                }
                else
                    target.erase(strpos + inkey.size(), inkey.size());
            relocate:
                SetXpos(curspos);
            }

            if(strpos != target.size())
            {
                curspos += target.size() - strpos;
                strpos = target.size();
                SetXpos(curspos);
            }
            // note: does not go to next line.
        }

        virtual void BeginInput()
        {
            InputError = false;
            GotEOL     = false;
            // Console:
            //   Read line into buffer. InputTo queries buffer.
            ReadLine(InputLineBuffer); // note: keeps cursor on same line
            InputLineBufferPos=0;
        }

        virtual std::string Input_N(std::size_t n)
        {
            // No echoing
            // FIXME: Don't take control chars.
            std::string res;
            for(; n > 0; --n) res += B_FuncINKEY_S(true);
            return res;
        }

        virtual int InputChar()
        {
            if(InputLineBufferPos < InputLineBuffer.size())
            {
                return InputLineBuffer[InputLineBufferPos++];
            }
            GotEOL = true;
            return -1;
        }

        virtual void GotOverflow()
        {
            InputError = true;
            *this << "Overflow\n";
        }
    private:
        void GFX_OutS(const char* buffer, std::size_t nbytes)
        {
            CurScreen->OutS(buffer, nbytes);
        }
        void SetXpos(unsigned xpos)
        {
            auto pos = CurScreen->GetCursorPos();
            pos.first = xpos;
            CurScreen->SetCursorPos(pos);
        }
    } cons;
