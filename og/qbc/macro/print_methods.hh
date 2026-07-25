#include "macro/printstreambase.hh"

    void PrintStreamBase::DoSPC(int count)
    {
        if(count < 0) count = 0;

        unsigned xsize = GetXsize();
        if(xsize) count %= xsize;

        std::string spaces(count, ' ');
        Write(&spaces[0], spaces.size());
    }
    void PrintStreamBase::DoTAB(int newpos)
    {
        --newpos;
        if(newpos < 0) newpos = 0;
        int xpos = GetXpos();
        unsigned xsize = GetXsize();
        if(xsize) newpos %= xsize;

        if(newpos < xpos) { xpos=newpos=0; DoCRLF(); }
        if(newpos > xpos) Write(std::string(newpos-xpos, ' '));
    }
    void PrintStreamBase::DoNextTAB()
    {
        const unsigned ColumnWidth = 14;
        static const char SpaceBuf[ColumnWidth+1] = "              "; // 14 spaces
        int xpos = GetXpos();
        int columnpos   = xpos % ColumnWidth;
        int need_spaces = ColumnWidth - columnpos;
        if(CheckFit(need_spaces))
            Write(SpaceBuf, need_spaces);
    }
    bool PrintStreamBase::CheckFit(int n_columns) // no const, it may print CRLF
    {
        int xsize = GetXsize(); if(!xsize) return true;
        int xpos = GetXpos();
        if(xpos+n_columns < xsize) return true;
        if(xpos > 0) DoCRLF();
        return false;
    }
    void PrintStreamBase::WriteWithFitCheck(const void* buf, std::size_t n)
    {
        CheckFit(n);
        Write(buf, n);
    }

    struct PrintSPCtag  { int count; };
    struct PrintTABtag  { int count; };
    struct PrintNextTABtag { };

    template<typename T, typename std::enable_if<B_IsFloatType<T>::value,void*>::type = nullptr>
    PrintStreamBase& operator<< (PrintStreamBase& out, const T& v)
    {
        std::ostringstream s; s << v; out.WriteWithFitCheck( s.str() ); return out;
    }

    template<typename T, typename std::enable_if<std::is_integral<T>::value,void*>::type = nullptr>
    PrintStreamBase& operator<< (PrintStreamBase& out, T v)
    {
        out.WriteWithFitCheck( std::to_string(v) ); return out;
    }

    inline PrintStreamBase& operator<< (PrintStreamBase& out, const std::string& v) { out.WriteWithFitCheck(v); return out; }
    inline PrintStreamBase& operator<< (PrintStreamBase& out, const char* v)        { out.WriteWithFitCheck(v, std::strlen(v)); return out; }
    inline PrintStreamBase& operator<< (PrintStreamBase& out, char v)               { out.WriteWithFitCheck(&v, 1); return out; }

    inline PrintStreamBase& operator<< (PrintStreamBase& out, PrintCRLFtag)    { out.DoCRLF();       return out; }
    inline PrintStreamBase& operator<< (PrintStreamBase& out, PrintNextTABtag) { out.DoNextTAB();    return out; }
    inline PrintStreamBase& operator<< (PrintStreamBase& out, PrintSPCtag t)   { out.DoSPC(t.count); return out; }
    inline PrintStreamBase& operator<< (PrintStreamBase& out, PrintTABtag t)   { out.DoTAB(t.count); return out; }
