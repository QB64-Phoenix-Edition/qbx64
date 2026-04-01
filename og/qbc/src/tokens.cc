#include "tokens.hh"

const std::string GetTokenName(QBtoken tok)
{
    unsigned ch = (unsigned)tok;
    if(ch < 256)
    {
        if(ch < 32 || ch >= 127)
        {
            if(!ch) return "end of file";
        literal:
            return "(char)" + std::to_string(ch);
        }
        if(ch == (unsigned)'\'') return "\"'\"";
        return "'" + std::string( std::size_t(1), char(ch) ) + "'";
    }
    switch(tok)
    {
    /* Note: GCC will warn if you fail to define some of the tokens here */
case OPENPARENS:
case CLOSEPARENS:
case ASTERISK:
case PLUS:
case COMMA:
case MINUS:
case PERIOD:
case SLASH:
case SEMICOLON:
case LESSTHAN:
case EQUALS:
case GREATERTHAN:
case BKSLASH:
case CIRCUMFLEX:
case HASHSYM:
    goto literal;

case ALIAS: return "ALIAS";
case ANY: return "ANY";
case CALL: return "CALL";
case CASE: return "CASE";
case CDECL: return "CDECL";
case COLONCHAR: return "':'";
case COMMON: return "COMMON";
case CONST: return "CONST";
case CRLF: return "end of line";
case DECLARE: return "DECLARE";
case DEFDBL: return "DEFDBL";
case DEFINT: return "DEFINT";
case DEFLNG: return "DEFLNG";
case DEFSNG: return "DEFSNG";
case DEFSTR: return "DEFSTR";
case DIM: return "DIM";
case DO: return "DO";
case DOUBLE: return "DOUBLE";
case ELSE: return "ELSE";
case ELSEIF: return "ELSEIF";
case ENDDEF: return "END DEF";
case ENDFUNCTION: return "END FUNCTION";
case ENDIF: return "END IF";
case ENDSELECT: return "END SELECT";
case ENDSUB: return "END SUB";
case ENDTYPE: return "END TYPE";
case EQV: return "EQV";
case ERASE: return "ERASE";
case FNIDENTIFIER: return "identifier that begins with FN";
case FUNCTION: return "FUNCTION";
case GREATEROREQUAL: return ">=";
case IDENTIFIER: return "identifier";
case IF: return "IF";
case IMP: return "IMP";
case IS: return "IS";
case LESSOREQUAL: return "<=";
case LET: return "LET";
case LONG: return "LONG";
case LOOP: return "LOOP";
case MOD: return "MOD";
case NOT: return "NOT";
case NOTEQUAL: return "<>";
case NUMBER: return "number";
case SELECT: return "SELECT";
case SINGLE: return "SINGLE";
case STATIC: return "STATIC";
case STRING: return "STRING";
case STRINGCONST: return "string const";
case SUB: return "SUB";
case THEN: return "THEN";
case TYPE: return "TYPE";
case UBOUND: return "UBOUND";
case UNTIL: return "UNTIL";
case WEND: return "WEND";
case WHILE: return "WHILE";
case extBYTE: return "_BYTE";
case extOFFSET: return "_OFFSET";
case extFLOAT: return "_FLOAT";
case extDEFINE: return "_DEFINE";
case extUNSIGNED: return "_UNSIGNED";
case extSHL: return "_SHL";
case extSHR: return "_SHR";
#include "data/lexnames.inc"
    }
    goto literal;
}
