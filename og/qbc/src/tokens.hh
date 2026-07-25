#ifndef qbTokensHH
#define qbTokensHH

#include <string>

enum QBtoken
{

/*  scroll down. empty lines have been inserted
 *  to make it easy to look up token numbers from
 *  the source (line number = token number)
 */






















    HASHSYM = 35,




    OPENPARENS = 40,
    CLOSEPARENS = 41,
    ASTERISK = 42,
    PLUS = 43,
    COMMA = 44,
    MINUS = 45,
    PERIOD = 46,
    SLASH = 47,











    SEMICOLON = 59,
    LESSTHAN = 60,
    EQUALS = 61,
    GREATERTHAN = 62,





























    BKSLASH = 92,

    CIRCUMFLEX = 94,


































































































































































    ALIAS = 256,
    ANY,
    CALL,
    CASE,
    CDECL,
    COLONCHAR,
    COMMON,
    CONST,
    CRLF,
    DECLARE,
    DEFDBL,
    DEFINT,
    DEFLNG,
    DEFSNG,
    DEFSTR,
    DIM,
    DO,
    DOUBLE,
    ELSE,
    ELSEIF,
    ENDDEF,
    ENDFUNCTION,
    ENDIF,
    ENDSELECT,
    ENDSUB,
    ENDTYPE,
    EQV,
    ERASE,
    FNIDENTIFIER,
    FUNCTION,
    GREATEROREQUAL,
    IDENTIFIER,
    IF,
    IMP,
    IS,
    LESSOREQUAL,
    LET,
    LONG,
    LOOP,
    MOD,
    NOT,
    NOTEQUAL,
    NUMBER,
    SELECT,
    SINGLE,
    STATIC,
    STRING,
    STRINGCONST,
    SUB,
    THEN,
    TYPE,
    UBOUND,
    UNTIL,
    WEND,
    WHILE,
    extBYTE,
    extOFFSET,
    extFLOAT,
    extDEFINE,
    extUNSIGNED,
    extSHL,
    extSHR,
#include "data/lexlist.inc"
};

const std::string GetTokenName(QBtoken tok);

#endif
