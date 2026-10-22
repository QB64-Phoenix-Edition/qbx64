#include "lexer.h"
#include <algorithm>
#include <cctype>
#include <unordered_map>

namespace compiler {

    // Token convenience methods
    bool Token::is_keyword() const {
        return (type >= TokenType::KW_AND && type <= TokenType::KW_ERL) || (type >= TokenType::KW_LEFT && type <= TokenType::KW_INSTR) ||
               (type >= TokenType::KW_INKEY && type <= TokenType::KW_TIME) || type == TokenType::KW_COMMAND || type == TokenType::KW_CHR ||
               type == TokenType::KW_SCREEN || type == TokenType::KW_ATN || type == TokenType::KW_LOG || type == TokenType::KW_EXP ||
               type == TokenType::KW_SGN || type == TokenType::KW_SWAP || type == TokenType::KW_ABS || type == TokenType::KW_COS || type == TokenType::KW_SQR ||
               type == TokenType::KW_TAB || type == TokenType::KW_TAN;
    }

    bool Token::is_operator() const {
        return (type >= TokenType::OP_PLUS && type <= TokenType::OP_IMP) || type == TokenType::OP_MOD;
    }

    bool Token::is_literal() const {
        return type == TokenType::INTEGER_LITERAL || type == TokenType::FLOAT_LITERAL || type == TokenType::STRING_LITERAL || type == TokenType::LINE_NUMBER;
    }

    const char *Token::type_name() const {
        switch (type) {
        // Keywords
        case TokenType::KW_AND:
            return "KW_AND";
        case TokenType::KW_AS:
            return "KW_AS";
        case TokenType::KW_ASC:
            return "KW_ASC";
        case TokenType::KW_ACCESS:
            return "KW_ACCESS";
        case TokenType::KW_APPEND:
            return "KW_APPEND";
        case TokenType::KW_BYVAL:
            return "KW_BYVAL";
        case TokenType::KW_BYREF:
            return "KW_BYREF";
        case TokenType::KW_BINARY:
            return "KW_BINARY";
        case TokenType::KW_BIN:
            return "KW_BIN";
        case TokenType::KW_CALL:
            return "KW_CALL";
        case TokenType::KW_CASE:
            return "KW_CASE";
        case TokenType::KW_CIRCLE:
            return "KW_CIRCLE";
        case TokenType::KW_CLS:
            return "KW_CLS";
        case TokenType::KW_CLEAR:
            return "KW_CLEAR";
        case TokenType::KW_CLOSE:
            return "KW_CLOSE";
        case TokenType::KW_CDBL:
            return "KW_CDBL";
        case TokenType::KW_CINT:
            return "KW_CINT";
        case TokenType::KW_CHDIR:
            return "KW_CHDIR";
        case TokenType::KW_CLNG:
            return "KW_CLNG";
        case TokenType::KW_COLOR:
            return "KW_COLOR";
        case TokenType::KW_COMMAND:
            return "KW_COMMAND";
        case TokenType::KW_CSNG:
            return "KW_CSNG";
        case TokenType::KW_CONST:
            return "KW_CONST";
        case TokenType::KW_DATA:
            return "KW_DATA";
        case TokenType::KW_DECLARE:
            return "KW_DECLARE";
        case TokenType::KW_DEF:
            return "KW_DEF";
        case TokenType::KW_DEFDBL:
            return "KW_DEFDBL";
        case TokenType::KW_DEFINT:
            return "KW_DEFINT";
        case TokenType::KW_DEFSNG:
            return "KW_DEFSNG";
        case TokenType::KW_DEFSTR:
            return "KW_DEFSTR";
        case TokenType::KW_DIM:
            return "KW_DIM";
        case TokenType::KW_DO:
            return "KW_DO";
        case TokenType::KW_DRAW:
            return "KW_DRAW";
        case TokenType::KW_ELSE:
            return "KW_ELSE";
        case TokenType::KW_ELSEIF:
            return "KW_ELSEIF";
        case TokenType::KW_END:
            return "KW_END";
        case TokenType::KW_END_IF:
            return "KW_END_IF";
        case TokenType::KW_END_SELECT:
            return "KW_END_SELECT";
        case TokenType::KW_END_SUB:
            return "KW_END_SUB";
        case TokenType::KW_END_FUNCTION:
            return "KW_END_FUNCTION";
        case TokenType::KW_END_TYPE:
            return "KW_END_TYPE";
        case TokenType::KW_ERROR:
            return "KW_ERROR";
        case TokenType::KW_ERR:
            return "KW_ERR";
        case TokenType::KW_ERL:
            return "KW_ERL";
        case TokenType::KW_EXIT:
            return "KW_EXIT";
        case TokenType::KW_ENVIRON:
            return "KW_ENVIRON";
        case TokenType::KW_ERASE:
            return "KW_ERASE";
        case TokenType::KW_FOR:
            return "KW_FOR";
        case TokenType::KW_FRE:
            return "KW_FRE";
        case TokenType::KW_FREEFILE:
            return "KW_FREEFILE";
        case TokenType::KW_FUNCTION:
            return "KW_FUNCTION";
        case TokenType::KW_GET:
            return "KW_GET";
        case TokenType::KW_GOSUB:
            return "KW_GOSUB";
        case TokenType::KW_GOTO:
            return "KW_GOTO";
        case TokenType::KW_IF:
            return "KW_IF";
        case TokenType::KW_INPUT:
            return "KW_INPUT";
        case TokenType::KW_INPUT_DOLLAR:
            return "KW_INPUT_DOLLAR";
        case TokenType::KW_INT:
            return "KW_INT";
        case TokenType::KW_KILL:
            return "KW_KILL";
        case TokenType::KW_LBOUND:
            return "KW_LBOUND";
        case TokenType::KW_LEN:
            return "KW_LEN";
        case TokenType::KW_LET:
            return "KW_LET";
        case TokenType::KW_LINE:
            return "KW_LINE";
        case TokenType::KW_LINE_INPUT:
            return "KW_LINE_INPUT";
        case TokenType::KW_LOCATE:
            return "KW_LOCATE";
        case TokenType::KW_LOCK:
            return "KW_LOCK";
        case TokenType::KW_LOOP:
            return "KW_LOOP";
        case TokenType::KW_LSET:
            return "KW_LSET";
        case TokenType::KW_MKDIR:
            return "KW_MKDIR";
        case TokenType::KW_MID:
            return "KW_MID";
        case TokenType::KW_MOD:
            return "KW_MOD";
        case TokenType::KW_NAME:
            return "KW_NAME";
        case TokenType::KW_NEXT:
            return "KW_NEXT";
        case TokenType::KW_NOT:
            return "KW_NOT";
        case TokenType::KW_ON:
            return "KW_ON";
        case TokenType::KW_OPEN:
            return "KW_OPEN";
        case TokenType::KW_OPTION:
            return "KW_OPTION";
        case TokenType::KW_OUTPUT:
            return "KW_OUTPUT";
        case TokenType::KW_OR:
            return "KW_OR";
        case TokenType::KW_PAINT:
            return "KW_PAINT";
        case TokenType::KW_PALETTE:
            return "KW_PALETTE";
        case TokenType::KW_PASET:
            return "KW_PASET";
        case TokenType::KW_PLAY:
            return "KW_PLAY";
        case TokenType::KW_POINT:
            return "KW_POINT";
        case TokenType::KW_PRESET:
            return "KW_PRESET";
        case TokenType::KW_PRINT:
            return "KW_PRINT";
        case TokenType::KW_PUT:
            return "KW_PUT";
        case TokenType::KW_RANDOM:
            return "KW_RANDOM";
        case TokenType::KW_RANDOMIZE:
            return "KW_RANDOMIZE";
        case TokenType::KW_READ:
            return "KW_READ";
        case TokenType::KW_RESTORE:
            return "KW_RESTORE";
        case TokenType::KW_REDIM:
            return "KW_REDIM";
        case TokenType::KW_REM:
            return "KW_REM";
        case TokenType::KW_RETURN:
            return "KW_RETURN";
        case TokenType::KW_RSET:
            return "KW_RSET";
        case TokenType::KW_RMDIR:
            return "KW_RMDIR";
        case TokenType::KW_SELECT:
            return "KW_SELECT";
        case TokenType::KW_SHARED:
            return "KW_SHARED";
        case TokenType::KW_SHELL:
            return "KW_SHELL";
        case TokenType::KW_SIN:
            return "KW_SIN";
        case TokenType::KW_SOUND:
            return "KW_SOUND";
        case TokenType::KW_SPACE:
            return "KW_SPACE";
        case TokenType::KW_SLEEP:
            return "KW_SLEEP";
        case TokenType::KW_STATIC:
            return "KW_STATIC";
        case TokenType::KW_STEP:
            return "KW_STEP";
        case TokenType::KW_STOP:
            return "KW_STOP";
        case TokenType::KW_STR:
            return "KW_STR";
        case TokenType::KW_STRING_S:
            return "KW_STRING_S";
        case TokenType::KW_SUB:
            return "KW_SUB";
        case TokenType::KW_SYSTEM:
            return "KW_SYSTEM";
        case TokenType::KW_TAB:
            return "KW_TAB";
        case TokenType::KW_THEN:
            return "KW_THEN";
        case TokenType::KW_TO:
            return "KW_TO";
        case TokenType::KW_TYPE:
            return "KW_TYPE";
        case TokenType::KW_UCASE:
            return "KW_UCASE";
        case TokenType::KW_UBOUND:
            return "KW_UBOUND";
        case TokenType::KW_LCASE:
            return "KW_LCASE";
        case TokenType::KW_USING:
            return "KW_USING";
        case TokenType::KW_WEND:
            return "KW_WEND";
        case TokenType::KW_WHILE:
            return "KW_WHILE";
        case TokenType::KW_WRITE:
            return "KW_WRITE";
        case TokenType::KW_XOR:
            return "KW_XOR";
        case TokenType::KW_HEX:
            return "KW_HEX";
        case TokenType::KW_OCT:
            return "KW_OCT";
        case TokenType::KW_LTRIM:
            return "KW_LTRIM";
        case TokenType::KW_RTRIM:
            return "KW_RTRIM";
        case TokenType::KW_KEY:
            return "KW_KEY";
        case TokenType::KW_LOF:
            return "KW_LOF";
        case TokenType::KW_LOC:
            return "KW_LOC";
        case TokenType::KW_SEEK:
            return "KW_SEEK";
        case TokenType::KW_EOF:
            return "KW_EOF";

        // Operators
        case TokenType::OP_PLUS:
            return "OP_PLUS";
        case TokenType::OP_MINUS:
            return "OP_MINUS";
        case TokenType::OP_MULTIPLY:
            return "OP_MULTIPLY";
        case TokenType::OP_DIVIDE:
            return "OP_DIVIDE";
        case TokenType::OP_INT_DIVIDE:
            return "OP_INT_DIVIDE";
        case TokenType::OP_POWER:
            return "OP_POWER";
        case TokenType::OP_MOD:
            return "OP_MOD";
        case TokenType::OP_ASSIGN:
            return "OP_ASSIGN";
        case TokenType::OP_EQUAL:
            return "OP_EQUAL";
        case TokenType::OP_NOT_EQUAL:
            return "OP_NOT_EQUAL";
        case TokenType::OP_LESS:
            return "OP_LESS";
        case TokenType::OP_GREATER:
            return "OP_GREATER";
        case TokenType::OP_LESS_EQUAL:
            return "OP_LESS_EQUAL";
        case TokenType::OP_GREATER_EQUAL:
            return "OP_GREATER_EQUAL";
        case TokenType::OP_AND:
            return "OP_AND";
        case TokenType::OP_OR:
            return "OP_OR";
        case TokenType::OP_NOT:
            return "OP_NOT";
        case TokenType::OP_XOR:
            return "OP_XOR";
        case TokenType::OP_EQV:
            return "OP_EQV";
        case TokenType::OP_IMP:
            return "OP_IMP";

        // Punctuation
        case TokenType::LPAREN:
            return "LPAREN";
        case TokenType::RPAREN:
            return "RPAREN";
        case TokenType::LBRACKET:
            return "LBRACKET";
        case TokenType::RBRACKET:
            return "RBRACKET";
        case TokenType::COMMA:
            return "COMMA";
        case TokenType::SEMICOLON:
            return "SEMICOLON";
        case TokenType::COLON:
            return "COLON";
        case TokenType::DOT:
            return "DOT";
        case TokenType::APOSTROPHE:
            return "APOSTROPHE";
        case TokenType::QUESTION:
            return "QUESTION";
        case TokenType::EXCLAMATION:
            return "EXCLAMATION";
        case TokenType::HASH:
            return "HASH";
        case TokenType::DOLLAR:
            return "DOLLAR";
        case TokenType::PERCENT:
            return "PERCENT";
        case TokenType::AMPERSAND:
            return "AMPERSAND";
        case TokenType::NEWLINE:
            return "NEWLINE";

        // Literals
        case TokenType::INTEGER_LITERAL:
            return "INTEGER_LITERAL";
        case TokenType::FLOAT_LITERAL:
            return "FLOAT_LITERAL";
        case TokenType::STRING_LITERAL:
            return "STRING_LITERAL";
        case TokenType::LINE_NUMBER:
            return "LINE_NUMBER";

        // Identifiers
        case TokenType::IDENTIFIER:
            return "IDENTIFIER";

        // Special
        case TokenType::END_OF_FILE:
            return "END_OF_FILE";
        case TokenType::UNKNOWN:
            return "UNKNOWN";
        case TokenType::ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
        }
    }

    // Lexer implementation
    Lexer::Lexer(const std::string &source) : source_(source), pos_(0), location_(1, 1, 0), peek_count_(0) {}

    void Lexer::reset() {
        pos_ = 0;
        location_ = SourceLocation(1, 1, 0);
        peek_count_ = 0;
    }

    char Lexer::peek_char() const {
        if (pos_ >= source_.length()) {
            return '\0';
        }
        return source_[pos_];
    }

    char Lexer::get_char() {
        if (pos_ >= source_.length()) {
            return '\0';
        }
        char c = source_[pos_++];
        update_location(c);
        return c;
    }

    void Lexer::update_location(char c) {
        if (c == '\n') {
            location_.line++;
            location_.column = 1;
        } else {
            location_.column++;
        }
        location_.offset = pos_;
    }

    Token Lexer::make_token(TokenType type, const std::string &value) const {
        return Token(type, value, location_);
    }

    void Lexer::skip_whitespace() {
        while (!at_end()) {
            char c = peek_char();
            if (c == ' ' || c == '\t' || c == '\r') {
                get_char();
            } else if (c == '\n') {
                break; // Don't skip newlines - they will be emitted as CRLF tokens
            } else {
                break;
            }
        }
    }

    void Lexer::skip_comment() {
        // REM comment
        if (peek_char() == 'R' || peek_char() == 'r') {
            size_t start = pos_;
            get_char();
            if ((peek_char() == 'E' || peek_char() == 'e') && (pos_ + 1 < source_.length() && (source_[pos_ + 1] == 'M' || source_[pos_ + 1] == 'm'))) {
                // This is a REM comment, skip to end of line
                while (!at_end() && peek_char() != '\n') {
                    get_char();
                }
                // Consume the newline to ensure it's emitted as a NEWLINE token
                if (!at_end() && peek_char() == '\n') {
                    get_char();
                }
                return;
            } else {
                // Not a REM comment, backtrack
                pos_ = start;
                return;
            }
        }

        // Single-line comment with apostrophe
        if (peek_char() == '\'') {
            while (!at_end() && peek_char() != '\n') {
                get_char();
            }
            // Consume the newline to ensure it's emitted as a NEWLINE token
            if (!at_end() && peek_char() == '\n') {
                get_char();
            }
        }
    }

    bool Lexer::is_identifier_start(char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
    }

    bool Lexer::is_identifier_char(char c) {
        return is_identifier_start(c) || (c >= '0' && c <= '9');
    }

    bool Lexer::is_digit(char c) {
        return c >= '0' && c <= '9';
    }

    bool Lexer::is_hex_digit(char c) {
        return is_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    }

    bool Lexer::is_octal_digit(char c) {
        return c >= '0' && c <= '7';
    }

    TokenType Lexer::keyword_lookup(const std::string &word) const {
        // Convert to uppercase for case-insensitive comparison
        std::string upper_word = word;
        std::transform(upper_word.begin(), upper_word.end(), upper_word.begin(), ::toupper);

        static const std::unordered_map<std::string, TokenType> keywords = {{"AND", TokenType::KW_AND},
                                                                            {"AS", TokenType::KW_AS},
                                                                            {"ASC", TokenType::KW_ASC},
                                                                            {"ACCESS", TokenType::KW_ACCESS},
                                                                            {"APPEND", TokenType::KW_APPEND},
                                                                            {"BYVAL", TokenType::KW_BYVAL},
                                                                            {"BYREF", TokenType::KW_BYREF},
                                                                            {"BEEP", TokenType::KW_BEEP},
                                                                            {"BINARY", TokenType::KW_BINARY},
                                                                            {"CALL", TokenType::KW_CALL},
                                                                            {"CASE", TokenType::KW_CASE},
                                                                            {"CIRCLE", TokenType::KW_CIRCLE},
                                                                            {"CLS", TokenType::KW_CLS},
                                                                            {"CLEAR", TokenType::KW_CLEAR},
                                                                            {"CLOSE", TokenType::KW_CLOSE},
                                                                            {"CDBL", TokenType::KW_CDBL},
                                                                            {"CINT", TokenType::KW_CINT},
                                                                            {"CHDIR", TokenType::KW_CHDIR},
                                                                            {"CLNG", TokenType::KW_CLNG},
                                                                            {"COLOR", TokenType::KW_COLOR},
                                                                            {"COMMAND$", TokenType::KW_COMMAND},
                                                                            {"CSNG", TokenType::KW_CSNG},
                                                                            {"CONST", TokenType::KW_CONST},
                                                                            {"DATA", TokenType::KW_DATA},
                                                                            {"DECLARE", TokenType::KW_DECLARE},
                                                                            {"DOUBLE", TokenType::KW_DOUBLE},
                                                                            {"DRAW", TokenType::KW_DRAW},
                                                                            {"DEF", TokenType::KW_DEF},
                                                                            {"DEFDBL", TokenType::KW_DEFDBL},
                                                                            {"DEFINT", TokenType::KW_DEFINT},
                                                                            {"DEFSNG", TokenType::KW_DEFSNG},
                                                                            {"DEFSTR", TokenType::KW_DEFSTR},
                                                                            {"DIM", TokenType::KW_DIM},
                                                                            {"DO", TokenType::KW_DO},
                                                                            {"DRAW", TokenType::KW_DRAW},
                                                                            {"ELSE", TokenType::KW_ELSE},
                                                                            {"ELSEIF", TokenType::KW_ELSEIF},
                                                                            {"END", TokenType::KW_END},
                                                                            {"ENDSELECT", TokenType::KW_END_SELECT},
                                                                            {"END SELECT", TokenType::KW_END_SELECT},
                                                                            {"ENDSUB", TokenType::KW_END_SUB},
                                                                            {"END SUB", TokenType::KW_END_SUB},
                                                                            {"ENDFUNCTION", TokenType::KW_END_FUNCTION},
                                                                            {"END FUNCTION", TokenType::KW_END_FUNCTION},
                                                                            {"ENDTYPE", TokenType::KW_END_TYPE},
                                                                            {"END TYPE", TokenType::KW_END_TYPE},
                                                                            {"ERROR", TokenType::KW_ERROR},
                                                                            {"ERR", TokenType::KW_ERR},
                                                                            {"ERL", TokenType::KW_ERL},
                                                                            {"EXIT", TokenType::KW_EXIT},
                                                                            {"ENVIRON", TokenType::KW_ENVIRON},
                                                                            {"ERASE", TokenType::KW_ERASE},
                                                                            {"FOR", TokenType::KW_FOR},
                                                                            {"FREEFILE", TokenType::KW_FREEFILE},
                                                                            {"FUNCTION", TokenType::KW_FUNCTION},
                                                                            {"GET", TokenType::KW_GET},
                                                                            {"GOSUB", TokenType::KW_GOSUB},
                                                                            {"GOTO", TokenType::KW_GOTO},
                                                                            {"IF", TokenType::KW_IF},
                                                                            {"INPUT", TokenType::KW_INPUT},
                                                                            {"INPUT$", TokenType::KW_INPUT_DOLLAR},
                                                                            {"INT", TokenType::KW_INT},
                                                                            {"INTEGER", TokenType::KW_INTEGER},
                                                                            {"KILL", TokenType::KW_KILL},
                                                                            {"LBOUND", TokenType::KW_LBOUND},
                                                                            {"LEN", TokenType::KW_LEN},
                                                                            {"LET", TokenType::KW_LET},
                                                                            {"LINE", TokenType::KW_LINE},
                                                                            {"LINEINPUT", TokenType::KW_LINE_INPUT},
                                                                            {"LINE INPUT", TokenType::KW_LINE_INPUT},
                                                                            {"LOCATE", TokenType::KW_LOCATE},
                                                                            {"LOCK", TokenType::KW_LOCK},
                                                                            {"LONG", TokenType::KW_LONG},
                                                                            {"LOOP", TokenType::KW_LOOP},
                                                                            {"LSET", TokenType::KW_LSET},
                                                                            {"MKDIR", TokenType::KW_MKDIR},
                                                                            {"MID", TokenType::KW_MID},
                                                                            {"MOD", TokenType::OP_MOD},
                                                                            {"NAME", TokenType::KW_NAME},
                                                                            {"NEXT", TokenType::KW_NEXT},
                                                                            {"PRESERVE", TokenType::KW_PRESERVE},
                                                                            {"SINGLE", TokenType::KW_SINGLE},
                                                                            {"STRING", TokenType::KW_STRING},
                                                                            {"UNTIL", TokenType::KW_UNTIL},
                                                                            {"NOT", TokenType::KW_NOT},
                                                                            {"ON", TokenType::KW_ON},
                                                                            {"OPEN", TokenType::KW_OPEN},
                                                                            {"OPTION", TokenType::KW_OPTION},
                                                                            {"OUTPUT", TokenType::KW_OUTPUT},
                                                                            {"OR", TokenType::KW_OR},
                                                                            {"PAINT", TokenType::KW_PAINT},
                                                                            {"PALETTE", TokenType::KW_PALETTE},
                                                                            {"PSET", TokenType::KW_PASET},
                                                                            {"PLAY", TokenType::KW_PLAY},
                                                                            {"PCOPY", TokenType::KW_PCOPY},
                                                                            {"POINT", TokenType::KW_POINT},
                                                                            {"PRESET", TokenType::KW_PRESET},
                                                                            {"PRINT", TokenType::KW_PRINT},
                                                                            {"PUT", TokenType::KW_PUT},
                                                                            {"RANDOM", TokenType::KW_RANDOM},
                                                                            {"RANDOMIZE", TokenType::KW_RANDOMIZE},
                                                                            {"READ", TokenType::KW_READ},
                                                                            {"RESTORE", TokenType::KW_RESTORE},
                                                                            {"RESUME", TokenType::KW_RESUME},
                                                                            {"REDIM", TokenType::KW_REDIM},
                                                                            {"REM", TokenType::KW_REM},
                                                                            {"RETURN", TokenType::KW_RETURN},
                                                                            {"RSET", TokenType::KW_RSET},
                                                                            {"RMDIR", TokenType::KW_RMDIR},
                                                                            {"CHAIN", TokenType::KW_CHAIN},
                                                                            {"RUN", TokenType::KW_RUN},
                                                                            {"SELECT", TokenType::KW_SELECT},
                                                                            {"SHARED", TokenType::KW_SHARED},
                                                                            {"SHELL", TokenType::KW_SHELL},
                                                                            {"SIN", TokenType::KW_SIN},
                                                                            {"SOUND", TokenType::KW_SOUND},
                                                                            {"NOISE", TokenType::KW_NOISE},
                                                                            {"SPACE$", TokenType::KW_SPACE},
                                                                            {"SPC", TokenType::KW_SPC},
                                                                            {"SLEEP", TokenType::KW_SLEEP},
                                                                            {"STATIC", TokenType::KW_STATIC},
                                                                            {"STEP", TokenType::KW_STEP},
                                                                            {"STOP", TokenType::KW_STOP},
                                                                            {"WIDTH", TokenType::KW_WIDTH},
                                                                            {"STR", TokenType::KW_STR},
                                                                            {"STRING$", TokenType::KW_STRING_S},
                                                                            {"SUB", TokenType::KW_SUB},
                                                                            {"SYSTEM", TokenType::KW_SYSTEM},
                                                                            {"THEN", TokenType::KW_THEN},
                                                                            {"TO", TokenType::KW_TO},
                                                                            {"TYPE", TokenType::KW_TYPE},
                                                                            {"UCASE$", TokenType::KW_UCASE},
                                                                            {"UBOUND", TokenType::KW_UBOUND},
                                                                            {"LCASE$", TokenType::KW_LCASE},
                                                                            {"USING", TokenType::KW_USING},
                                                                            {"VIEW", TokenType::KW_VIEW},
                                                                            {"VIEW PRINT", TokenType::KW_VIEW_PRINT},
                                                                            {"WEND", TokenType::KW_WEND},
                                                                            {"WHILE", TokenType::KW_WHILE},
                                                                            {"WRITE", TokenType::KW_WRITE},
                                                                            {"XOR", TokenType::KW_XOR},
                                                                            {"HEX$", TokenType::KW_HEX},
                                                                            {"OCT$", TokenType::KW_OCT},
                                                                            {"BIN$", TokenType::KW_BIN},
                                                                            {"STR$", TokenType::KW_STR},
                                                                            {"KEY", TokenType::KW_KEY},
                                                                            {"LOF", TokenType::KW_LOF},
                                                                            {"LOC", TokenType::KW_LOC},
                                                                            {"SEEK", TokenType::KW_SEEK},
                                                                            {"EOF", TokenType::KW_EOF},
                                                                            {"SPACE$", TokenType::KW_SPACE},
                                                                            {"UCASE$", TokenType::KW_UCASE},
                                                                            {"LCASE$", TokenType::KW_LCASE},
                                                                            {"COMMAND$", TokenType::KW_COMMAND},
                                                                            {"ENVIRON$", TokenType::KW_ENVIRON},
                                                                            {"LTRIM$", TokenType::KW_LTRIM},
                                                                            {"RTRIM$", TokenType::KW_RTRIM},
                                                                            {"SCREEN", TokenType::KW_SCREEN},
                                                                            {"ATN", TokenType::KW_ATN},
                                                                            {"LOG", TokenType::KW_LOG},
                                                                            {"EXP", TokenType::KW_EXP},
                                                                            {"FILES", TokenType::KW_FILES},
                                                                            {"FRE", TokenType::KW_FRE},
                                                                            {"SGN", TokenType::KW_SGN},
                                                                            {"FIX", TokenType::KW_FIX},
                                                                            {"SWAP", TokenType::KW_SWAP},
                                                                            {"ABS", TokenType::KW_ABS},
                                                                            {"COS", TokenType::KW_COS},
                                                                            {"SQR", TokenType::KW_SQR},
                                                                            {"TAB", TokenType::KW_TAB},
                                                                            {"TAN", TokenType::KW_TAN},
                                                                            {"CSRLIN", TokenType::KW_CSRLIN},
                                                                            {"POS", TokenType::KW_POS},
                                                                            {"VAL", TokenType::KW_VAL},
                                                                            {"TIMER", TokenType::KW_TIMER},
                                                                            {"RND", TokenType::KW_RND},
                                                                            {"FREEFILE", TokenType::KW_FREEFILE},
                                                                            {"POINT", TokenType::KW_POINT},
                                                                            {"DATE$", TokenType::KW_DATE},
                                                                            {"TIME$", TokenType::KW_TIME},
                                                                            {"LEFT$", TokenType::KW_LEFT},
                                                                            {"RIGHT$", TokenType::KW_RIGHT},
                                                                            {"INSTR", TokenType::KW_INSTR},
                                                                            {"INKEY$", TokenType::KW_INKEY},
                                                                            {"CHR$", TokenType::KW_CHR}};

        auto it = keywords.find(upper_word);
        if (it != keywords.end()) {
            return it->second;
        }
        return TokenType::IDENTIFIER;
    }

    Token Lexer::read_line_number() {
        SourceLocation start_loc = location_;
        std::string value;

        while (!at_end() && is_digit(peek_char())) {
            value += get_char();
        }

        if (value.empty()) {
            return make_token(TokenType::ERROR, "Expected line number");
        }

        return Token(TokenType::LINE_NUMBER, value, start_loc);
    }

    Token Lexer::read_identifier() {
        SourceLocation start_loc = location_;
        std::string value;

        value += get_char(); // First character (already validated as identifier start)

        while (!at_end() && is_identifier_char(peek_char())) {
            value += get_char();
        }

        // Check for label (identifier followed by colon) - check BEFORE type suffix
        if (!at_end() && peek_char() == ':') {
            value += get_char(); // Consume the colon
            return Token(TokenType::LABEL, value, start_loc);
        }

        // Check for type suffix (only if not a label)
        if (!at_end()) {
            char c = peek_char();
            if (c == '%' || c == '&' || c == '!' || c == '#' || c == '$') {
                value += get_char();
            }
        }

        // Check for string function keywords with $ suffix
        // These need to be recognized as keywords, not identifiers
        if (value == "MID$") {
            return Token(TokenType::KW_MID, value, start_loc);
        }
        if (value == "LEFT$") {
            return Token(TokenType::KW_LEFT, value, start_loc);
        }
        if (value == "INPUT$") {
            return Token(TokenType::KW_INPUT_DOLLAR, value, start_loc);
        }
        if (value == "RIGHT$") {
            return Token(TokenType::KW_RIGHT, value, start_loc);
        }
        if (value == "STRING$") {
            return Token(TokenType::KW_STRING, value, start_loc);
        }
        if (value == "SPACE$") {
            return Token(TokenType::KW_SPACE, value, start_loc);
        }
        if (value == "UCASE$") {
            return Token(TokenType::KW_UCASE, value, start_loc);
        }
        if (value == "LCASE$") {
            return Token(TokenType::KW_LCASE, value, start_loc);
        }
        if (value == "HEX$") {
            return Token(TokenType::KW_HEX, value, start_loc);
        }
        if (value == "OCT$") {
            return Token(TokenType::KW_OCT, value, start_loc);
        }
        if (value == "LTRIM$") {
            return Token(TokenType::KW_LTRIM, value, start_loc);
        }
        if (value == "RTRIM$") {
            return Token(TokenType::KW_RTRIM, value, start_loc);
        }
        if (value == "INKEY$") {
            return Token(TokenType::KW_INKEY, value, start_loc);
        }
        if (value == "CHR$") {
            return Token(TokenType::KW_CHR, value, start_loc);
        }
        if (value == "STR$") {
            return Token(TokenType::KW_STR, value, start_loc);
        }
        if (value == "TIME$") {
            return Token(TokenType::KW_TIME, value, start_loc);
        }
        if (value == "DATE$") {
            return Token(TokenType::KW_DATE, value, start_loc);
        }
        if (value == "ENVIRON$") {
            return Token(TokenType::KW_ENVIRON, value, start_loc);
        }
        if (value == "COMMAND$") {
            return Token(TokenType::KW_COMMAND, value, start_loc);
        }
        if (value == "BIN$") {
            return Token(TokenType::KW_BIN, value, start_loc);
        }
        if (value == "STR$") {
            return Token(TokenType::KW_STR, value, start_loc);
        }

        // Check for multi-word keywords (END IF, END SELECT, END SUB, END FUNCTION,
        // END TYPE)
        if (value == "END" && !at_end() && peek_char() == ' ') {
            // Save position for backtracking
            size_t backup_pos = pos_;
            SourceLocation backup_loc = location_;

            // Skip the space
            get_char();

            // If at EOF after consuming space, backtrack and return single END token
            if (at_end()) {
                pos_ = backup_pos;
                location_ = backup_loc;
                return Token(TokenType::KW_END, value, start_loc);
            }

            // Read the next word
            std::string next_word;
            while (!at_end() && is_identifier_char(peek_char())) {
                next_word += get_char();
            }

            // Check if it's a valid multi-word keyword
            if (next_word == "IF") {
                return Token(TokenType::KW_END_IF, "END IF", start_loc);
            } else if (next_word == "SELECT") {
                return Token(TokenType::KW_END_SELECT, "END SELECT", start_loc);
            } else if (next_word == "SUB") {
                return Token(TokenType::KW_END_SUB, "END SUB", start_loc);
            } else if (next_word == "FUNCTION") {
                return Token(TokenType::KW_END_FUNCTION, "END FUNCTION", start_loc);
            } else if (next_word == "TYPE") {
                return Token(TokenType::KW_END_TYPE, "END TYPE", start_loc);
            } else {
                // Not a valid multi-word keyword, backtrack
                pos_ = backup_pos;
                location_ = backup_loc;
                // Return just END as a token
                return Token(TokenType::KW_END, value, start_loc);
            }
        }

        // Check if it's a keyword
        TokenType type = keyword_lookup(value);

        return Token(type, value, start_loc);
    }

    Token Lexer::read_string_literal() {
        SourceLocation start_loc = location_;
        std::string value;

        get_char(); // Skip opening quote

        while (!at_end()) {
            char c = get_char();
            if (c == '"') {
                // End of string - closing quote already consumed by get_char()
                return Token(TokenType::STRING_LITERAL, value, start_loc);
            } else if (c == '\n') {
                // Unterminated string
                return make_token(TokenType::ERROR, "Unterminated string literal");
            } else {
                value += c;
            }
        }

        return make_token(TokenType::ERROR, "Unterminated string literal");
    }

    Token Lexer::read_hex_number() {
        SourceLocation start_loc = location_;
        std::string value = "&H";

        get_char(); // Skip '&'
        get_char(); // Skip 'H' or 'h'

        while (!at_end() && is_hex_digit(peek_char())) {
            value += get_char();
        }

        return Token(TokenType::INTEGER_LITERAL, value, start_loc);
    }

    Token Lexer::read_octal_number() {
        SourceLocation start_loc = location_;
        std::string value = "&O";

        get_char(); // Skip '&'
        get_char(); // Skip 'O' or 'o'

        while (!at_end() && is_octal_digit(peek_char())) {
            value += get_char();
        }

        return Token(TokenType::INTEGER_LITERAL, value, start_loc);
    }

    Token Lexer::read_integer() {
        SourceLocation start_loc = location_;
        std::string value;

        while (!at_end() && is_digit(peek_char())) {
            value += get_char();
        }

        // Check for type suffix
        if (!at_end()) {
            char c = peek_char();
            if (c == '%') {
                value += get_char();
            } else if (c == '&') {
                value += get_char();
            }
        }

        return Token(TokenType::INTEGER_LITERAL, value, start_loc);
    }

    Token Lexer::read_float() {
        SourceLocation start_loc = location_;
        std::string value;

        // Read integer part
        while (!at_end() && is_digit(peek_char())) {
            value += get_char();
        }

        // Read decimal point and fractional part
        if (!at_end() && peek_char() == '.') {
            value += get_char();
            while (!at_end() && is_digit(peek_char())) {
                value += get_char();
            }
        }

        // Read exponent
        if (!at_end() && (peek_char() == 'E' || peek_char() == 'e')) {
            value += get_char();
            if (!at_end() && (peek_char() == '+' || peek_char() == '-')) {
                value += get_char();
            }
            while (!at_end() && is_digit(peek_char())) {
                value += get_char();
            }
        }

        // Check for type suffix
        if (!at_end()) {
            char c = peek_char();
            if (c == '!' || c == '#') {
                value += get_char();
            }
        }

        return Token(TokenType::FLOAT_LITERAL, value, start_loc);
    }

    Token Lexer::read_number() {
        // Check for hex literal (&H or &h)
        if (peek_char() == '&') {
            if (pos_ + 1 < source_.length() && (source_[pos_ + 1] == 'H' || source_[pos_ + 1] == 'h')) {
                return read_hex_number();
            }
            if (pos_ + 1 < source_.length() && (source_[pos_ + 1] == 'O' || source_[pos_ + 1] == 'o')) {
                return read_octal_number();
            }
        }

        // Check if it's a line number (number at column 1 followed by space or colon)
        if (location_.column == 1) {
            size_t temp_pos = pos_;
            while (temp_pos < source_.length() && is_digit(source_[temp_pos])) {
                temp_pos++;
            }
            if (temp_pos < source_.length() && (source_[temp_pos] == ' ' || source_[temp_pos] == ':')) {
                // This is a line number
                SourceLocation start_loc = location_;
                std::string value;
                while (!at_end() && is_digit(peek_char())) {
                    value += get_char();
                }
                return Token(TokenType::LINE_NUMBER, value, start_loc);
            }
        }

        // Check if it's a float (has decimal point or exponent)
        size_t temp_pos = pos_;
        bool has_decimal = false;
        bool has_exponent = false;

        while (temp_pos < source_.length() && is_digit(source_[temp_pos])) {
            temp_pos++;
        }

        if (temp_pos < source_.length() && source_[temp_pos] == '.') {
            has_decimal = true;
            temp_pos++;
            while (temp_pos < source_.length() && is_digit(source_[temp_pos])) {
                temp_pos++;
            }
        }

        if (temp_pos < source_.length() && (source_[temp_pos] == 'E' || source_[temp_pos] == 'e')) {
            has_exponent = true;
            temp_pos++;
            if (temp_pos < source_.length() && (source_[temp_pos] == '+' || source_[temp_pos] == '-')) {
                temp_pos++;
            }
            while (temp_pos < source_.length() && is_digit(source_[temp_pos])) {
                temp_pos++;
            }
        }

        if (has_decimal || has_exponent) {
            return read_float();
        }

        return read_integer();
    }

    Token Lexer::read_operator_or_punctuation() {
        SourceLocation start_loc = location_;
        char c = get_char();

        switch (c) {
        case '+':
            return Token(TokenType::OP_PLUS, "+", start_loc);
        case '-':
            return Token(TokenType::OP_MINUS, "-", start_loc);
        case '*':
            return Token(TokenType::OP_MULTIPLY, "*", start_loc);
        case '/':
            return Token(TokenType::OP_DIVIDE, "/", start_loc);
        case '\\':
            return Token(TokenType::OP_INT_DIVIDE, "\\", start_loc);
        case '^':
            return Token(TokenType::OP_POWER, "^", start_loc);
        case '=':
            return Token(TokenType::OP_ASSIGN, "=", start_loc);
        case '<':
            if (!at_end() && peek_char() == '>') {
                get_char();
                return Token(TokenType::OP_NOT_EQUAL, "<>", start_loc);
            }
            if (!at_end() && peek_char() == '=') {
                get_char();
                return Token(TokenType::OP_LESS_EQUAL, "<=", start_loc);
            }
            return Token(TokenType::OP_LESS, "<", start_loc);
        case '>':
            if (!at_end() && peek_char() == '<') {
                get_char();
                return Token(TokenType::OP_NOT_EQUAL, "><", start_loc);
            }
            if (!at_end() && peek_char() == '=') {
                get_char();
                return Token(TokenType::OP_GREATER_EQUAL, ">=", start_loc);
            }
            return Token(TokenType::OP_GREATER, ">", start_loc);
        case '(':
            return Token(TokenType::LPAREN, "(", start_loc);
        case ')':
            return Token(TokenType::RPAREN, ")", start_loc);
        case '[':
            return Token(TokenType::LBRACKET, "[", start_loc);
        case ']':
            return Token(TokenType::RBRACKET, "]", start_loc);
        case ',':
            return Token(TokenType::COMMA, ",", start_loc);
        case ';':
            return Token(TokenType::SEMICOLON, ";", start_loc);
        case ':':
            return Token(TokenType::COLON, ":", start_loc);
        case '.':
            return Token(TokenType::DOT, ".", start_loc);
        case '\'':
            return Token(TokenType::APOSTROPHE, "'", start_loc);
        case '?':
            return Token(TokenType::QUESTION, "?", start_loc);
        case '!':
            return Token(TokenType::EXCLAMATION, "!", start_loc);
        case '#':
            return Token(TokenType::HASH, "#", start_loc);
        case '$':
            return Token(TokenType::DOLLAR, "$", start_loc);
        case '%':
            return Token(TokenType::PERCENT, "%", start_loc);
        case '&':
            return Token(TokenType::AMPERSAND, "&", start_loc);
        default:
            return Token(TokenType::UNKNOWN, std::string(1, c), start_loc);
        }
    }

    Token Lexer::next_token() {
        // Return buffered peek token if available
        if (peek_count_ > 0) {
            Token token = peek_buffer_[0];
            // Shift buffer
            for (size_t i = 0; i < peek_count_ - 1; i++) {
                peek_buffer_[i] = peek_buffer_[i + 1];
            }
            peek_count_--;
            return token;
        }

        return read_next_token();
    }

    Token Lexer::read_next_token() {
        // Skip whitespace (but not newlines)
        skip_whitespace();

        // Check for end of file
        if (at_end()) {
            return make_token(TokenType::END_OF_FILE, "");
        }

        // Emit CRLF token for newline (statement separator)
        if (peek_char() == '\n') {
            get_char();
            // After consuming newline, check if we're at EOF
            if (at_end()) {
                return make_token(TokenType::END_OF_FILE, "");
            }
            return make_token(TokenType::NEWLINE, "\n");
        }

        // Check for comments
        skip_comment();
        if (at_end()) {
            return make_token(TokenType::END_OF_FILE, "");
        }

        // Skip whitespace again after comment
        skip_whitespace();
        if (at_end()) {
            return make_token(TokenType::END_OF_FILE, "");
        }

        // Emit CRLF token for newline after comment
        if (peek_char() == '\n') {
            get_char();
            // After consuming newline, check if we're at EOF
            if (at_end()) {
                return make_token(TokenType::END_OF_FILE, "");
            }
            return make_token(TokenType::NEWLINE, "\n");
        }

        char c = peek_char();

        // Line number (starts at beginning of line with digit)
        if (location_.column == 1 && is_digit(c)) {
            return read_line_number();
        }

        // String literal
        if (c == '"') {
            return read_string_literal();
        }

        // Number
        if (is_digit(c) || (c == '&' && pos_ + 1 < source_.length() &&
                            (source_[pos_ + 1] == 'H' || source_[pos_ + 1] == 'h' || source_[pos_ + 1] == 'O' || source_[pos_ + 1] == 'o'))) {
            return read_number();
        }

        // Identifier or keyword
        if (is_identifier_start(c)) {
            return read_identifier();
        }

        // Operator or punctuation
        return read_operator_or_punctuation();
    }

    Token Lexer::peek_token(size_t ahead) {
        // Simple implementation: save state, read token, restore state
        // This is inefficient but correct
        size_t old_pos = pos_;
        SourceLocation old_loc = location_;

        Token token = read_next_token();

        // Restore state
        pos_ = old_pos;
        location_ = old_loc;

        return token;
    }

} // namespace compiler
