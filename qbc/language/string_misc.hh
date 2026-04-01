//$TOKEN        LSET
//$STATEMENT    V=S

    void B_StmtLSET(std::string& result, const std::string& input)
    {
        std::size_t copy_length = std::min( result.size(), input.size() );
        std::size_t pad_length  = std::max( result.size(), input.size() );

        result.replace(0, copy_length, input, 0, copy_length);
        result.replace(copy_length, pad_length-copy_length, pad_length-copy_length, ' ');
    }

//$TOKEN        RSET
//$STATEMENT    V=S

    void B_StmtRSET(std::string& result, const std::string& input)
    {
        std::size_t copy_length = std::min( result.size(), input.size() );
        std::size_t pad_length  = std::max( result.size(), input.size() );

        result.replace(pad_length-copy_length, copy_length, input, 0, copy_length);
        result.replace(0, pad_length-copy_length, pad_length-copy_length, ' ');
    }

//$TOKEN        LEFT$
//$STR_FUNCTION (S,N)

    std::string B_FuncLEFT_S(const std::string& s, long count)
    {
        if(unlikely(count < 0)) B_ERROR(5);
        if((std::size_t)count >= s.size()) return s;
        return s.substr(0, count);
    }

    std::string B_FuncLEFT_S(std::string&& s, long count)
    {
        if(unlikely(count < 0)) B_ERROR(5);
        if(likely((std::size_t)count < s.size()))
            s.erase(count);
        return std::move(s);
    }

//$TOKEN        RIGHT$
//$STR_FUNCTION (S,N)

    std::string B_FuncRIGHT_S(const std::string& s, long count)
    {
        if(unlikely(count < 0)) B_ERROR(5);
        if((std::size_t)count >= s.size()) return s;
        return s.substr(s.size()-count, count);
    }

    std::string B_FuncRIGHT_S(std::string&& s, long count)
    {
        if(unlikely(count < 0)) B_ERROR(5);
        if((std::size_t)count < s.size())
            s.erase(0, s.size()-count);
        return std::move(s);
    }

//$TOKEN        MID$
//$STATEMENT    (V,N,N)=S

    void B_StmtMID_S(std::string& target, int offset, int number, const std::string& input)
    {
        std::size_t offs = offset-1; // unsigned
        if(number < 0 || std::size_t(offset+number) >= target.size()) B_ERROR(5); // illegal function call
        target.replace(offs, number, input);
    }

//$TOKEN        MID$
//$STATEMENT    (V,N)=S

    void B_StmtMID_S(std::string& target, int offset, const std::string& input)
    {
        std::size_t offs = offset-1; // unsigned
        if(number < 0 || offs >= target.size()) B_ERROR(5); // illegal function call
        target.replace(offs, number, input);
    }

//$TOKEN        MID$
//$STR_FUNCTION (S,N,N)

    std::string B_FuncMID_S(const std::string& s, int pos, int count)
    {
        std::size_t p = pos-1; // unsigned
        if(unlikely(pos <= 0 || count < 0)) B_ERROR(5);
        if(p >= s.size()) return {};
        return s.substr(p, count);
    }

    std::string B_FuncMID_S(std::string&& s, int pos, int count)
    {
        std::size_t p = pos-1; // unsigned
        if(unlikely(pos <= 0 || count < 0)) B_ERROR(5);
        if(p >= s.size()) return {};
        s.erase(p+count);
        s.erase(0, p);
        return std::move(s);
    }

//$TOKEN        MID$
//$STR_FUNCTION (S,N)

    std::string B_FuncMID_S(const std::string& s, int pos)
    {
        std::size_t p = pos-1; // unsigned
        if(unlikely(pos <= 0)) B_ERROR(5);
        if(p >= s.size()) return {};
        return s.substr(p);
    }

    std::string B_FuncMID_S(std::string&& s, int pos)
    {
        std::size_t p = pos-1; // unsigned
        if(unlikely(pos <= 0)) B_ERROR(5);
        s.erase(0, p);
        return std::move(s);
    }

//$TOKEN        LTRIM$
//$STR_FUNCTION (S)

    std::string B_FuncLTRIM_S(const std::string& s)
    {
        std::size_t p = 0;
        while(p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p;
        return s.substr(p);
    }

    std::string B_FuncLTRIM_S(std::string&& s)
    {
        std::size_t p = 0;
        while(p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p;

        s.erase(0, p);
        return std::move(s);
    }

//$TOKEN        RTRIM$
//$STR_FUNCTION (S)

    std::string B_FuncRTRIM_S(const std::string& s)
    {
        std::size_t q = s.size();
        while(q > 0 && (s[q-1]==' ' || s[q-1]=='\t')) --q;
        return s.substr(0, q);
    }

    std::string B_FuncRTRIM_S(std::string&& s)
    {
        std::size_t q = s.size();
        while(q > 0 && (s[q-1]==' ' || s[q-1]=='\t')) --q;
        s.erase(q);
        return std::move(s);
    }

//$TOKEN        CHR$
//$STR_FUNCTION (N)

    std::string B_FuncCHR_S(long n) __attribute__((regparm(2)));
    std::string B_FuncCHR_S(long n)
    {
        if(unlikely(n < 0 || n > 255)) B_ERROR(5); // illegal function call"
        return std::string( std::size_t(1), char(n) );
    }

//$TOKEN        ASC
//$STATEMENT    (V,N)=N

    void B_StmtASC(std::string& s, int offset, int n) // MID$(s, offset, 1) = CHR$(value) (qb64 extension)
    {
        std::size_t p = offset-1; // produces unsigned
        if(unlikely(p >= s.size())) B_ERROR(5); // illegal function call
        if(unlikely(n < 0 || n > 255)) B_ERROR(5); // illegal function call
        s[p] = (char)n;
    }

//$TOKEN        ASC
//$NUM_FUNCTION (S)

    BAS_UBYTE B_FuncASC(const std::string& s)
    {
        if(unlikely(s.empty())) B_ERROR(5); // illegal function call
        return (unsigned char) s[0];
    }

//$TOKEN        LCASE$
//$STR_FUNCTION (S)

#include <cctype>

    std::string B_FuncLCASE_S(const std::string& s)
    {
        std::string result = s;
        for(char& c: result) c = std::tolower(c);
        return result;
    }

    std::string B_FuncLCASE_S(std::string&& s)
    {
        for(char& c: s) c = std::tolower(c);
        return std::move(s);
    }

//$TOKEN        UCASE$
//$STR_FUNCTION (S)

#include <cctype>
#include "macro/ucases.hh"

    std::string B_FuncUCASE_S(std::string&& s)
    {
        for(char& c: s) c = std::toupper(c);
        return std::move(s);
    }
