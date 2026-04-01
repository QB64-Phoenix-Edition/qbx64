//$TOKEN        FILES
//$STATEMENT    s

#include <glob.h>
#include "macro/translate_errno.hh"
#include "macro/stdout.hh"

    extern "C" { int FILES_err(const char* epath, int eerrno); }
    int FILES_err(const char*, int eerrno) { B_ERROR(B_ERROR_TranslateErrno(eerrno)); }
    void B_StmtFILES(const std::string& pattern)
    {
        static const char spaces18[18]={' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' '};
        const char* request = (pattern.empty() || pattern == "*.*") ? "*" : pattern.c_str();
        glob_t g {};
        switch(glob(request, GLOB_NOESCAPE | GLOB_PERIOD | GLOB_BRACE | GLOB_TILDE | GLOB_MARK, FILES_err, &g))
        {
            case GLOB_NOSPACE: B_ERROR(7); // out of memory
            case GLOB_ABORTED: B_ERROR(57); // device I/O error
            case GLOB_NOMATCH: B_ERROR(53); // file not found
            default: B_ERROR(5); // illegal function call
            case 0: break;
        }
        auto& out = GET_STDOUT();

        unsigned which_column = 0;
        for(int directories=2; --directories>=0; )
            for(std::size_t n=0; n<g.gl_pathc; ++n)
            {
                std::string s = g.gl_pathv[n];
                bool trailing_slash = false;
                while(!s.empty())
                {
                    auto slashpos = s.find('/');
                    if(slashpos == s.npos) break;
                    // detect trailing slash, which signifies directories
                    if(slashpos == s.size()-1) { trailing_slash = true; s.erase(s.size()-1, 1); break; }
                    s.erase(0, slashpos+1);
                }
                if(directories != trailing_slash) continue;

                auto period_pos = s.rfind('.');
                while(period_pos > 0 && s[period_pos-1]=='.') --period_pos;
                if(!period_pos && s.size() > 1 && s[1] != '.') period_pos = s.npos;

                auto limit      = s.size();
                if(period_pos != s.npos) limit = period_pos;

                std::size_t column = limit;
                out.Write(&s[0], limit);
                if(period_pos != s.npos)
                {
                    if(column < 8) { out.Write(spaces18, 8-column); column = 8; }
                    out.Write(s.c_str()+period_pos, s.size()-period_pos);
                    column += s.size()-period_pos;
                }
                if(trailing_slash)
                {
                    if(column < 12) { out.Write(spaces18, 12-column); column = 12; }
                    out.Write("<DIR>", 5); column += 5;
                }
                which_column += (column+17) / 18;
                if(which_column >= 4)
                {
                    out.DoCRLF();
                    which_column = 0;
                }
                else if(column % 18)
                {
                    unsigned missing = 18 - column%18;
                    out.Write(spaces18, missing);
                }
            }
        if(which_column != 0) out.DoCRLF();
        out.Write("          0 Bytes free", 22); out.DoCRLF();
        /* TODO:  "01234567890 Bytes free\n" - report actual amount */
        globfree(&g);
    }
