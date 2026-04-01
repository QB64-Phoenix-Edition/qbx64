#include <vector>
#include <cstdio>
#include <list>
#include <algorithm>
#include <unordered_map>

#include "lexer.hh"
#include "dprintf.hh"
#include "binding.hh"
#include "util.hh"

static const std::unordered_map<std::string, QBtoken> ReservedWords /* Does not need to be sorted */
{
    { "ALIAS"      ,  ALIAS },
    { "ANY"        ,  ANY },
    { "CALL"       ,  CALL },
    { "CASE"       ,  CASE },
    { "CDECL"      ,  CDECL },
    { "COMMON"     ,  COMMON },
    { "CONST"      ,  CONST },
    { "DECLARE"    ,  DECLARE },
    { "DEFDBL"     ,  DEFDBL },
    { "DEFINT"     ,  DEFINT },
    { "DEFLNG"     ,  DEFLNG },
    { "DEFSNG"     ,  DEFSNG },
    { "DEFSTR"     ,  DEFSTR },
    { "DIM"        ,  DIM },
    { "DO"         ,  DO },
    { "DOUBLE"     ,  DOUBLE },
    { "ELSE"       ,  ELSE },
    { "ELSEIF"     ,  ELSEIF },
    { "EQV"        ,  EQV },
    { "ERASE"      ,  ERASE },
    { "FUNCTION"   ,  FUNCTION },
    { "IF"         ,  IF },
    { "IMP"        ,  IMP },
    { "IS"         ,  IS },
    { "LET"        ,  LET },
    { "LONG"       ,  LONG },
    { "LOOP"       ,  LOOP },
    { "MOD"        ,  MOD },
    { "NOT"        ,  NOT },
    { "SELECT"     ,  SELECT },
    { "SINGLE"     ,  SINGLE },
    { "STATIC"     ,  STATIC },
    { "STRING"     ,  STRING },
    { "SUB"        ,  SUB },
    { "THEN"       ,  THEN },
    { "TYPE"       ,  TYPE },
    { "UBOUND"     ,  UBOUND /* array */ },
    { "UNTIL"      ,  UNTIL },
    { "WEND"       ,  WEND },
    { "WHILE"      ,  WHILE },
    { "_DEFINE"    ,  extDEFINE },
    { "_BYTE"      ,  extBYTE },
    { "_FLOAT"     ,  extFLOAT },
    { "_SHL"       ,  extSHL },
    { "_SHR"       ,  extSHR },
    { "_OFFSET"    ,  extOFFSET },
    { "_UNSIGNED"  ,  extUNSIGNED },
#include "data/lextokens.inc"
};

static const struct
{
    QBtoken token1, token2;
    QBtoken result;

    /* The reason why this is not a const-initialized std::unordered_map is
     * because we may need to insert multiple elements with the same token1 key,
     * and that would require a particular (inconvenient) structure in the array.
     */
} ComboTokens_Const[] = /* Does not need to be sorted */
{
    { END,DEF,       ENDDEF },
    { END,FUNCTION,  ENDFUNCTION },
    { END,IF,        ENDIF },
    { END,SELECT,    ENDSELECT },
    { END,SUB,       ENDSUB },
    { END,TYPE,      ENDTYPE },
#include "data/lexpairs.inc"
};

struct saved_yy_context
{
    LexLocation loc;
    LexLocation loc_at_begin_of_token;
    std::FILE *fp;

    std::vector<char>::iterator buffer_limit;
    std::vector<char>::iterator buffer_cursor;
    std::vector<char>::iterator buffer_marker;
    std::vector<char>::iterator buffer_begin;
    std::vector<char> buffer;
    int condition;

    void InitBuffer()
    {
        buffer.clear();
        buffer_limit  = buffer.begin();
        buffer_cursor = buffer.begin();
        buffer_marker = buffer.begin();
        buffer_begin  = buffer.begin();
    }
    void Catchup()
    {
        buffer.erase(buffer.begin(), buffer_cursor);
        buffer_cursor = buffer.begin();
        buffer_marker = buffer.begin();
        buffer_begin  = buffer.begin();
        buffer_limit  = buffer.end();
        loc_at_begin_of_token = loc;
        FillBuffer(1);
    }
    void FillBuffer(unsigned n)
    {
        if( (buffer_limit-buffer_cursor) <= n)
            n -= (buffer_limit - buffer_cursor);
        if(!fp || !n) return;

        std::size_t cursor = buffer_cursor - buffer.begin();
        std::size_t marker = buffer_marker - buffer.begin();
        std::size_t begin  = buffer_begin  - buffer.begin();

        for(; n > 0; --n)
        {
            int c;
            do c = std::fgetc(fp); while(c == '\r' || c == '\32');
            if(c == '_')
            {
                do { c = std::fgetc(fp); } while(c == '\r' || c == '\32');
                if(c == '\n')
                {
                    c = std::fgetc(fp);
                    ++loc.line; loc.col=1;
                }
                else { ungetc(c, fp); c = '_'; }
            }
            if(c == EOF) { std::fclose(fp); fp = nullptr; break; }
            switch(c)
            {
                case '\n': ++loc.line; loc.col=1; break;
                case '\t': loc.col = 1 + ((loc.col+7)&~7); break;
                default: ++loc.col;
            }

            buffer.push_back( char(c) );
        }
        if(!fp)
        {
            buffer.push_back('\32');
        }
        buffer_cursor = buffer.begin() + cursor;
        buffer_marker = buffer.begin() + marker;
        buffer_begin  = buffer.begin() + begin;
        buffer_limit = buffer.end();
    }

    void Debug(int state, char ch)
    {
#ifdef LEXER_DEBUG
        dprintf(dp_lexer, "Lexer state%6d with '%c'; Row %d,column %d - Buffer(%4u/%2u): %s\n",
                state,ch, loc_at_begin_of_token.line,loc_at_begin_of_token.col,
                buffer.size(), Get().size(), Get());
#else
        state=state; ch=ch;
#endif
    }

    std::string Get(/*std::size_t skip_begin=0, std::size_t skip_end=0*/) const
    {
        return std::string( buffer_begin/*+skip_begin*/, buffer_cursor/*-skip_end*/ );
    }
};

static saved_yy_context ctx;
static std::list<saved_yy_context> contexts;
static QBtoken prev_return = CRLF;
static std::unordered_map<unsigned, std::unordered_map<unsigned, QBtoken>> ComboTokens;

LexerResult yylval;

void yyStartFile(std::FILE *fp, const char *name)
{
    ctx.loc.line     = 1;
    ctx.loc.col      = 1;
    ctx.loc.filename = name;
    /* .fp and .state are filled at $INCLUDE. */
    ctx.fp           = fp;
    ctx.condition    = -1;
    ctx.InitBuffer();

    if(ComboTokens.empty())
        for(const auto& c: ComboTokens_Const)
            ComboTokens[c.token1].insert( { c.token2, c.result } );

    SetDefVarType("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "!"); // DEFSNG A-Z
}
bool yyEndFile(void)
{
    if(ctx.fp) std::fclose(ctx.fp);
    if(contexts.empty()) return false;

    ctx = std::move( contexts.back() );
    contexts.pop_back();
    return true;
}
const LexLocation& yyGetLocation()
{
     return ctx.loc_at_begin_of_token;
}

const std::string LexLocation::stringify() const
{
    return filename + ":" + std::to_string(line) + ":" + std::to_string(col);
}

void yyerror(const std::string& msg)
{
    yyerror(msg, ctx.loc);
}
void yyerror(const std::string& msg, const LexLocation& loc)
{
    dprintf(dp_errors, "%s: Error: %s\n", loc.stringify(), msg);
}

void yywarning(const std::string& msg)
{
    yywarning(msg, ctx.loc);
}
void yywarning(const std::string& msg, const LexLocation& loc)
{
    dprintf(dp_warnings, "%s: Warning: %s\n", loc.stringify(), msg);
}

QBtoken LexerGetToken()
{
/*!re2c

digit = [0-9];
bindigit = [0-1];
octdigit = [0-7];
hexdigit = [0-9A-Fa-f];
blank = [ \t]+;
sign  = [-+];

typelengthsuffix  = ([1-9] [0-9]*)?;
stringtypesuffix  = "$" typelengthsuffix?;
floattypesuffix   = "!" | "#" | "##";
unsignedtypesuffix = "~";
bittypesuffix     = unsignedtypesuffix? "`" typelengthsuffix?;
integertypesuffix = unsignedtypesuffix? ( "%" | "%%" | "&" | "%&" ) | bittypesuffix;
typesuffix = stringtypesuffix | integertypesuffix | floattypesuffix;

re2c:define:YYCTYPE = "unsigned char";
re2c:yych:conversion = 1;
re2c:indent:string = "    ";
re2c:define:YYDEBUG  = "ctx.Debug";
*/
    enum YYCONDTYPE { yycINITIAL=-1, yycDEFCMD, yycDATA, yycCOMMENT/*, yycCOMMENT_NOTMETA, yycINCLUDE*/ };

    #define YYGETCONDITION()   ctx.condition
    #define YYSETCONDITION(n)  ctx.condition=(n)
    #define YYLIMIT   ctx.buffer_limit
    #define YYCURSOR  ctx.buffer_cursor
    #define YYMARKER  ctx.buffer_marker
    #define YYFILL(n) ctx.FillBuffer(n)

    static std::pair<LexerResult,QBtoken> pending;
    static bool token_pending = false;
    unsigned num_base = 10;

    #define Return(val)            do { prev_return = QBtoken(val); goto CheckReturn; } while(0)
    #define ReturnAfterBlanks(val) do { prev_return = QBtoken(val); goto EatBlanksAndReturn; } while(0)

    if(token_pending)
    {
        yylval = std::move( pending.first );
        token_pending = false;
        Return(pending.second);
    }

//RESCAN:
    ctx.Catchup();
    switch(YYGETCONDITION())
    {
        case yycINITIAL: goto yyc_INITIAL;
        case yycDEFCMD: goto yyc_DEFCMD;
        case yycDATA: goto yyc_DATA;
        case yycCOMMENT: goto yyc_COMMENT;
        /*case yycCOMMENT_NOTMETA: goto yyc_COMMENT_NOTMETA;*/
        /*case yycINCLUDE: goto yyc_INCLUDE;*/
    }

gotEOF: //^Z
    if(yyEndFile()) goto yyc_INCLUDE_RETURN;
    Return (0);
gotInvalid:
    dprintf(dp_errors, "Unknown character: '%c'\n", YYCURSOR[-1]);
    goto yyc_INITIAL_ENTRY;

yyc_INITIAL_ENTRY:
    ctx.Catchup();
    YYSETCONDITION(yycINITIAL);
yyc_INITIAL:
/*!re2c
    /* Grammar begins: */

    /* Identifiers (and reserved words) */
[a-zA-Z] [a-z_A-Z0-9]* typesuffix? |
"_"      [a-z_A-Z0-9]+ typesuffix?

    {
        yylval.str = std::move(ctx.Get());
        auto ucased = UCase(yylval.str);
        auto i = ReservedWords.find(ucased);
        if(i != ReservedWords.end())
        {
            // These special commands, including REM, can only be recognized
            // at statement boundaries. Otherwise send the tokens verbatim,
            // and let parser.cc deal with the problem.
            if(prev_return != THEN      && prev_return != ELSE
            && prev_return != COLONCHAR && prev_return != CRLF
            && prev_return != NUMBER) goto default_branch;
            switch(i->second)
            {
                /* Exception: DATA */
                case DATA:      { YYSETCONDITION(yycDATA); ReturnAfterBlanks(DATA); }
                /* Exception: DEFTYPE commands */
                case DEFINT:    { yylval.numtype = "%"; goto yyc_DEFCMD_ENTRY; }
                case DEFSNG:    { yylval.numtype = "!"; goto yyc_DEFCMD_ENTRY; }
                case DEFDBL:    { yylval.numtype = "#"; goto yyc_DEFCMD_ENTRY; }
                case DEFSTR:    { yylval.numtype = "$"; goto yyc_DEFCMD_ENTRY; }
                case DEFLNG:    { yylval.numtype = "&"; goto yyc_DEFCMD_ENTRY; }
                case extDEFINE: { yylval.numtype.clear(); goto yyc_DEFCMD_ENTRY; }
                /* Exception: REM */
                case REM:
                  #ifdef LEXER_DEBUG
                    dprintf(dp_lexer, "REM acquired. Prev_return = %s\n", GetTokenName(prev_return));
                  #endif
                    YYSETCONDITION(yycCOMMENT);
                    if(prev_return == THEN || prev_return == ELSE)
                    {
                        // If REM follows a THEN or ELSE, it is treated as a statement.
                        // This means that "IF 0 THEN REM xx" is a shortif, not a longif.
                        Return(REM);
                    }
                    /* REM starts a comment only when at statement boundary */
                    /* REM always ends in a CRLF, so return the CRLF now.   */
                    return CRLF;
                default:
                default_branch:
                    ReturnAfterBlanks(i->second);
            }
        }
        if(ucased.size() >= 2 && ucased[0] == 'F' && ucased[1] == 'N')
            ReturnAfterBlanks(FNIDENTIFIER);
        else
            ReturnAfterBlanks(IDENTIFIER);
    }

/* Hexadecimal/octal/binary: Always integer type */
"+"? '&H' { num_base = 16; goto yyc_INTEGER; }
"+"? '&O' { num_base =  8; goto yyc_INTEGER; }
"+"? '&B' { num_base =  2; goto yyc_INTEGER; }

/* Automatic type deduction for base-10 numeric constants:
 *     Options:
 *           digits decimalpart exponent suffix  result
 *           no     no          no       no      invalid
 *           no     no          no       int     invalid
 *           no     no          no       flt     invalid
 *           no     no          d        no      invalid
 *           no     no          d        int     invalid
 *           no     no          d        flt     invalid
 *           no     no          e        no      invalid
 *           no     no          e        int     invalid
 *           no     no          e        flt     invalid
 *           no     yes         no       no      automatic: single, double or float
 *           no     yes         no       int     invalid
 *           no     yes         no       flt     explicit, but error if overflow the range (not possible)
 *           no     yes         d        no      automatic: double/float
 *           no     yes         d        int     invalid
 *           no     yes         d        flt     invalid
 *           no     yes         e        no      automatic: single/float
 *           no     yes         e        int     invalid
 *           no     yes         e        flt     invalid
 *           yes    no          no       no      automatic: integer types if range, single/double/float otherwise
 *           yes    no          no       int     explicit, but error if overflow the range
 *           yes    no          no       flt     explicit, but error if overflow the range
 *           yes    no          d        no      automatic: double/float
 *           yes    no          d        int     invalid
 *           yes    no          d        flt     invalid
 *           yes    no          e        no      automatic: single/float
 *           yes    no          e        int     invalid
 *           yes    no          e        flt     invalid
 *           yes    yes         no       no      automatic: single, double or float
 *           yes    yes         no       int     invalid
 *           yes    yes         no       flt     explicit, but error if overflow the range
 *           yes    yes         d        no      automatic: double/float
 *           yes    yes         d        int     invalid
 *           yes    yes         d        flt     invalid
 *           yes    yes         e        no      automatic: single/float
 *           yes    yes         e        int     invalid
 *           yes    yes         e        flt     invalid
 */
/* Integer-like constants without explicit type.
 * Also float constants without explicit type
 * Also exponentless numbers with explicit type
 * Also numbers with an exponent.
 */
   sign? (digit+ ("." digit*)?
        |        ("." digit+))
         (integertypesuffix
         | floattypesuffix
         | [DEde] sign? digit+
         )?
  {
    //fprintf(stderr, "Integer: '%s'\n", yytext);
    auto s = ctx.Get(); const char* yytext = s.c_str();
    char exponent = 0;
    for(char& c: s) if(c=='d' || c=='D') { exponent = c; c = 'e'; } // Change 'd' into 'e' for strtold
               else if(c=='e' || c=='E') { exponent = c; }

    char *endp;
    yylval.had_sign = *yytext=='-' || *yytext=='+';
    yylval.str      = yytext;
    if(*yytext=='+') ++yytext;

    errno = 0;
    if(*yytext == '-')
      yylval.number  = (std::strtoll(yytext,&endp,10));
    else
      yylval.number  = (std::strtoull(yytext,&endp,10));
    // See if it fits in _some_ integer type
    if(errno == 0)
    {
      if(yylval.number <= 0xFFFFFFFFul && yylval.number >= -0x80000000l)
      {
        if(!*endp)
        {
          yylval.numtype.clear();
          goto AutomaticIntegerDeduction;
        }
        // Integer type suffix?
        if(*endp == '%' || *endp == '~' || *endp == '&' || *endp == '`')
        {
          yylval.numtype = endp;
          ReturnAfterBlanks(NUMBER);
        }
        // It has a float type suffix, or a decimal point,
        // or an exponent. Discard the integer result.
      }
      else
      {
        // Integer type suffix?
        if(*endp == '%' || *endp == '~' || *endp == '&' || *endp == '`')
        {
          // Treat as int64
          yylval.numtype = endp;
          ReturnAfterBlanks(NUMBER);
        }
      }
    }
    else
    {
      // Integer type suffix?
      if(*endp == '%' || *endp == '~' || *endp == '&' || *endp == '`')
      {
        yylval.numtype = endp;
        goto float_out_of_range;
      }
    }

    if(exponent == 'd') goto explicit_double;
    errno = 0;
    yylval.number  = (std::strtof(yytext,&endp));
    yylval.numtype = "!"; // single
    if(errno == ERANGE)
    {
      if(std::string(endp) == "!") goto float_out_of_range;
      if(exponent == 'e') goto explicit_float;
    explicit_double:;
      errno = 0;
      yylval.number  = (std::strtod(yytext,&endp));
      yylval.numtype = "#"; // double
      if(errno == ERANGE)
      {
        if(std::string(endp) == "#") goto float_out_of_range;
    explicit_float:
        yylval.number  = (std::strtold(yytext,&endp));
        yylval.numtype = "##"; // float
      }
    }
    else
    {
       if(std::string(endp) == "#") goto explicit_double;
       if(std::string(endp) == "##") goto explicit_float;
    }
    // Integer type suffix?
    if(*endp == '%' || *endp == '~' || *endp == '&' || *endp == '`')
    {
      yyerror("Integer suffix is invalid in a floating point constant " + s);
    }
    ReturnAfterBlanks(NUMBER);
float_out_of_range:
    yyerror("Out of range error in " + s);
    ReturnAfterBlanks(NUMBER);
  }

"?"      { ReturnAfterBlanks(PRINT); }
":"      { ReturnAfterBlanks(COLONCHAR); }
"\n"     { ReturnAfterBlanks(CRLF); }

"<"   { ReturnAfterBlanks (LESSTHAN); }
">"   { ReturnAfterBlanks (GREATERTHAN); }
"<="  { ReturnAfterBlanks (LESSOREQUAL); }
">="  { ReturnAfterBlanks (GREATEROREQUAL); }
"<>"  |
"><"  |
"!="  { ReturnAfterBlanks (NOTEQUAL); }
"="   { ReturnAfterBlanks (EQUALS); }

'"'   { goto yyc_STRING; }

"#"   { ReturnAfterBlanks (HASHSYM); }
"-"   { ReturnAfterBlanks (MINUS); }
"+"   { ReturnAfterBlanks (PLUS); }
"*"   { ReturnAfterBlanks (ASTERISK); }
"/"   { ReturnAfterBlanks (SLASH); }
"\\"  { ReturnAfterBlanks (BKSLASH); }
","   { ReturnAfterBlanks (COMMA); }
";"   { ReturnAfterBlanks (SEMICOLON); }
"("   { ReturnAfterBlanks (OPENPARENS); }
")"   { ReturnAfterBlanks (CLOSEPARENS); }
"."   { ReturnAfterBlanks (PERIOD); }
"^"   { ReturnAfterBlanks (CIRCUMFLEX); }

    /* Comments */
"'"  { YYSETCONDITION(yycCOMMENT); return(CRLF); }

    /* Blank */
[ \t]  { ctx.Catchup(); goto yyc_INITIAL; }
"\032" { goto gotEOF; }
[^ ]   { goto gotInvalid; }
*/


yyc_DEFCMD_ENTRY:
    ctx.Catchup(); yylval.str.clear();
    YYSETCONDITION(yycDEFCMD);
yyc_DEFCMD:
/*!re2c
    /* Def ranges */
[a-zA-Z] blank? "-" blank? [a-zA-Z]
    { auto s = ctx.Get();
      char first = std::toupper(s.front());
      char last  = std::toupper(s.back());
      if(first > last) std::swap(first, last);
      for(char c=first; c<=last; ++c) yylval.str += c;
      ctx.Catchup(); goto yyc_DEFCMD;
    }
    /* Def single character. */
[a-zA-Z]
    { yylval.str += std::toupper(ctx.buffer_begin[0]);
      ctx.Catchup(); goto yyc_DEFCMD;
    }

    /* Ignore comma and space */
[, \t] { ctx.Catchup(); goto yyc_DEFCMD; }

    /* Anything else, including two-or-more-character words: Pass control to parser.cc */
[a-zA-Z] ([a-zA-Z0-9_!%$#&~`]) | [^ ]
    { YYSETCONDITION(yycINITIAL); YYCURSOR = ctx.buffer_begin; Return (extDEFINE); }
*/


/*yyc_DATA_ENTRY:
    YYSETCONDITION(yycDATA);*/
yyc_DATA:
/*!re2c
    /* Ignore space in DATA */
[ \t] { ctx.Catchup(); goto yyc_DATA; }

    /* Data string (quoted) */
'"'    { goto yyc_STRING; }

    /* Data string (unquoted). Don't eat leading spaces or trailing spaces (as per QB behavior) */
[^":,\n \t\032][^:,\n \t\032]* ([ \t]+ [^:,\n \t\032]+)*
  {
    yylval.str = ctx.Get();
    ReturnAfterBlanks(STRINGCONST);
  }
","       { ReturnAfterBlanks(COMMA); }
""        { goto yyc_INITIAL_ENTRY; /* end of data */ }
*/


yyc_STRING:
    ctx.Catchup();
/*!re2c
[^"\n\032]*
  {
    yylval.str = ctx.Get();
    if(*YYCURSOR == '"') ++YYCURSOR;
    return STRINGCONST;
    // Will return to the previous context (yyc_INITIAL or yyc_DATA).
  }
"" { /* This rule is never met. It is here only to inhibit a bug in re2c. */ }
*/

yyc_INTEGER:
  {
    //ctx.Catchup(); - Do Not do this here.
/*!re2c
hexdigit+ integertypesuffix? {
    auto s = ctx.Get(); const char* yytext = s.c_str();
    yylval.had_sign = *yytext=='+';
    if(*yytext=='+') ++yytext;
    char*endp;
    yylval.number  = (std::strtoull(yytext+2,&endp, num_base));
    bool warned = false;
    while((*endp >= '0' && *endp <= '9')
       || (*endp >= 'A' && *endp <= 'F')
       || (*endp >= 'a' && *endp <= 'f'))
    {
      if(!warned)
      {
        yyerror("'%c' is an invalid digit in a base-%u number \"%s\""_f % *endp % num_base % s);
        warned = true;
      }
      ++endp;
    }
    yylval.numtype = endp;
    goto AutomaticIntegerDeduction;
  }
[%&`~]* { yyerror("Syntax error: &H/&O/&B must be followed by digits"); Return(NUMBER); }
"" { /* This rule is never met. It is here only to inhibit a bug in re2c. */ }
*/
  }

AutomaticIntegerDeduction:
    if(yylval.numtype.empty())
    {
      if(yylval.number > ~0u)               yylval.numtype = "~%&";
      else if(yylval.number >= 0x80000000u) yylval.numtype = "~&";
      else if(yylval.number >= 0x10000u) yylval.numtype = "&";
      else if(yylval.number >= 0x8000u)  yylval.numtype = "~%";
      else if(yylval.number >= 0x100u)   yylval.numtype = "%";
      else if(yylval.number > 0u)        yylval.numtype = "~%%";
      else if(yylval.number >= -0x80)    yylval.numtype = "%%";
      else if(yylval.number >= -0x8000)  yylval.numtype = "%";
      else if(yylval.number >= -0x80000000) yylval.numtype = "&";
      else yylval.numtype = "%&";
    }
    //fprintf(stderr, "-> %Lg\n", yylval.number);
    ReturnAfterBlanks(NUMBER);

yyc_COMMENT:
/*!re2c
    /* Note that in QuickBASIC, $DYNAMICabcdef is interpreted as $DYNAMIC.
     * We replicate the same behavior here.
     */
blank? '$DYNAMIC'       { Return (metaDYNAMIC); }
blank? '$STATIC'        { Return (metaSTATIC);  }
blank? '$MAGICAL'       {
    dprintf(dp_warnings, "There is no $MAGICAL keyword. It is QBC's term for arrays that are passed as function parameters, because they can be of any type and size, only determined at runtime. Any occurrence of $MAGICAL is treated just as a regular comment.\n");
                   ctx.Catchup();
                   goto yyc_COMMENT;
                 }
blank? '$INCLUDE:' blank? "'" { goto yyc_INCLUDE_ENTRY; }
  /* anything else: meta-statements no longer recognized */
blank? ""               { goto yyc_COMMENT_NOTMETA_ENTRY; }
"" { /* This rule is never met. It is here only to inhibit a bug in re2c. */ }
*/


yyc_COMMENT_NOTMETA_ENTRY:
    /*YYSETCONDITION(yycCOMMENT_NOTMETA);*/
/*yyc_COMMENT_NOTMETA:*/

/*!re2c
/* Eat the rest of the comment */
[^\n\032]* "\n"?   { YYSETCONDITION(yycINITIAL);
                     ReturnAfterBlanks (CRLF);
                     /* When initiated by REM, a REM was returned once, so we need to also return CRLF.
                      * Otherwise this CRLF is redundant. */
                   }
"" { /* This rule is never met. It is here only to inhibit a bug in re2c. */ }
*/


yyc_INCLUDE_ENTRY:
    ctx.Catchup();
    /*YYSETCONDITION(yycINCLUDE);*/
/*yyc_INCLUDE:*/
/*!re2c
[^'\n\032]+
  {
    /* Insert an include file */
    auto s = ctx.Get(); const char* yytext = s.c_str();
    dprintf(dp_lexer, "Meta $INCLUDE: '%s'\n", yytext);

    ctx.Catchup();
    contexts.emplace_back( std::move(ctx) );

    std::FILE* fp = std::fopen(yytext, "rt");
    if(!fp)
    {
        dprintf(dp_errors, "Error: unable to open include file %s\n", yytext);
        ctx.fp = nullptr;
        return static_cast<QBtoken>(0);
    }
    yyStartFile(fp, yytext);
    goto yyc_INITIAL_ENTRY;
  }
"" { yyc_INCLUDE_RETURN: goto yyc_COMMENT_NOTMETA_ENTRY; }
*/

EatBlanksAndReturn:
    for(;;)
    {
        if( (YYLIMIT-YYCURSOR) < 1) YYFILL(1);
        if(*YYCURSOR!=' ' && *YYCURSOR!='\t') break;
        ++YYCURSOR;
    }
    goto CheckReturn;

CheckReturn:
    // Special handling for "GO TO". "GO" must not be made into a token.
    // Do this here instead of in a grammar rule, to avoid interpreting "GO TOAD" as "GOTO AD".
    /* We could also do this in the parser, but since there are a number
     * of situations where GOTO can be expected (verbatim, IF..GOTO, ON..GOTO etc)
     * it is easier to do it here in the lexer.
     */
    if(prev_return == IDENTIFIER && UCase(yylval.str) == "GO")
    {
        LexerResult first_result = std::move(yylval);
        QBtoken first_token  = prev_return;
        QBtoken second_token = LexerGetToken();
        if(second_token == TO)
            return GOTO;

        // Oops. Wasn't a combo. Now we have two tokens.
        // Let's put the second one pending, and return the first one.
        token_pending = true;
        pending.first  = std::move(yylval);
        pending.second = second_token;

        yylval = std::move(first_result);
        return first_token;
    }

    auto i = ComboTokens.find(prev_return);
    if(i == ComboTokens.end())
        return prev_return;

    LexerResult first_result = std::move(yylval);
    QBtoken first_token  = prev_return;
    QBtoken second_token = LexerGetToken();
    auto j = i->second.find(second_token);
    if(j != i->second.end())
        return j->second;

    // Oops. Wasn't a combo. Now we have two tokens.
    // Let's put the second one pending, and return the first one.
    token_pending = true;
    pending.first  = std::move(yylval);
    pending.second = second_token;

    yylval = std::move(first_result);
    return first_token;
}
