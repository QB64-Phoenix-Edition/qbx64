#ifndef QBCOMPILER_LEXER_H
#define QBCOMPILER_LEXER_H

#include <cstdint>
#include <string>

namespace compiler {

    // Token type enumeration for all BASIC tokens
    enum class TokenType {
        // Keywords
        KW_AND,
        KW_AS,
        KW_ASC,
        KW_ACCESS,
        KW_APPEND,
        KW_BYVAL,
        KW_BYREF,
        KW_BINARY,
        KW_BIN,
        KW_CALL,
        KW_CASE,
        KW_CIRCLE,
        KW_CLS,
        KW_CLEAR,
        KW_CLOSE,
        KW_BEEP,
        KW_CDBL,
        KW_CINT,
        KW_CHDIR,
        KW_CLNG,
        KW_COLOR,
        KW_COMMAND,
        KW_CONST,
        KW_CSNG,
        KW_DATA,
        KW_DECLARE,
        KW_DEF,
        KW_DEFDBL,
        KW_DEFINT,
        KW_DEFSNG,
        KW_DEFSTR,
        KW_DIM,
        KW_DO,
        KW_DOUBLE,
        KW_DRAW,
        KW_ELSE,
        KW_ELSEIF,
        KW_END,
        KW_END_IF,
        KW_END_SELECT,
        KW_END_SUB,
        KW_END_FUNCTION,
        KW_END_TYPE,
        KW_ERROR,
        KW_EXIT,
        KW_ENVIRON,
        KW_ERASE,
        KW_FILES,
        KW_FIX,
        KW_FLOAT,
        KW_FOR,
        KW_FRE,
        KW_FREEFILE,
        KW_FUNCTION,
        KW_GET,
        KW_GOSUB,
        KW_GOTO,
        KW_IF,
        KW_INPUT,
        KW_INPUT_DOLLAR,
        KW_INT,
        KW_INTEGER,
        KW_KILL,
        KW_LBOUND,
        KW_LEN,
        KW_LET,
        KW_LINE,
        KW_LINE_INPUT,
        KW_LOCATE,
        KW_LOCK,
        KW_LONG,
        KW_LOOP,
        KW_LSET,
        KW_MKDIR,
        KW_MID,
        KW_MOD,
        KW_NAME,
        KW_NEXT,
        KW_PRESERVE,
        KW_SINGLE,
        KW_STRING,
        KW_UCASE,
        KW_LCASE,
        KW_UNTIL,
        KW_NOT,
        KW_ON,
        KW_OPEN,
        KW_OPTION,
        KW_OUTPUT,
        KW_OR,
        KW_PAINT,
        KW_PALETTE,
        KW_PASET,
        KW_PLAY,
        KW_PCOPY,
        KW_POINT,
        KW_PRESET,
        KW_PRINT,
        KW_PUT,
        KW_RANDOM,
        KW_RANDOMIZE,
        KW_READ,
        KW_RESTORE,
        KW_RESUME,
        KW_REDIM,
        KW_REM,
        KW_RETURN,
        KW_RSET,
        KW_RMDIR,
        KW_CHAIN,
        KW_RUN,
        KW_SELECT,
        KW_SHARED,
        KW_SHELL,
        KW_SIN,
        KW_SOUND,
        KW_SPACE,
        KW_SPC,
        KW_SLEEP,
        KW_STATIC,
        KW_STEP,
        KW_NOISE,
        KW_STOP,
        KW_WIDTH,
        KW_STR,
        KW_STRING_S,
        KW_SUB,
        KW_SYSTEM,
        KW_THEN,
        KW_TO,
        KW_TYPE,
        KW_UBOUND,
        KW_USING,
        KW_VIEW,
        KW_VIEW_PRINT,
        KW_WEND,
        KW_WHILE,
        KW_WRITE,
        KW_XOR,
        KW_HEX,
        KW_OCT,
        KW_LTRIM,
        KW_RTRIM,
        KW_KEY,
        KW_LOF,
        KW_LOC,
        KW_SEEK,
        KW_EOF,
        KW_ERR,
        KW_ERL,

        // Labels
        LABEL,

        // Operators
        OP_PLUS,          // +
        OP_MINUS,         // -
        OP_MULTIPLY,      // *
        OP_DIVIDE,        // /
        OP_INT_DIVIDE,    // backslash
        OP_POWER,         // ^
        OP_MOD,           // MOD
        OP_ASSIGN,        // =
        OP_EQUAL,         // =
        OP_NOT_EQUAL,     // <> or ><
        OP_LESS,          // <
        OP_GREATER,       // >
        OP_LESS_EQUAL,    // <=
        OP_GREATER_EQUAL, // >=
        OP_AND,           // AND
        OP_OR,            // OR
        OP_NOT,           // NOT
        OP_XOR,           // XOR
        OP_EQV,           // EQV
        OP_IMP,           // IMP

        // Punctuation
        LPAREN,      // (
        RPAREN,      // )
        LBRACKET,    // [
        RBRACKET,    // ]
        COMMA,       // ,
        SEMICOLON,   // ;
        COLON,       // :
        DOT,         // .
        APOSTROPHE,  // '
        QUESTION,    // ?
        EXCLAMATION, // !
        HASH,        // #
        DOLLAR,      // $
        PERCENT,     // %
        AMPERSAND,   // &
        NEWLINE,     // \n

        // Literals
        INTEGER_LITERAL,
        FLOAT_LITERAL,
        STRING_LITERAL,
        LINE_NUMBER,
        KW_LEFT,
        KW_RIGHT,
        KW_INSTR,

        // Identifiers
        IDENTIFIER,

        // Special
        END_OF_FILE,
        UNKNOWN,
        ERROR,
        KW_INKEY,
        KW_CHR,
        KW_SCREEN,
        KW_ATN,
        KW_LOG,
        KW_EXP,
        KW_SGN,
        KW_SWAP,
        KW_ABS,
        KW_COS,
        KW_SQR,
        KW_TAB,
        KW_TAN,
        KW_CSRLIN,
        KW_POS,
        KW_VAL,
        KW_TIMER,
        KW_RND,
        KW_DATE,
        KW_TIME
    };

    // Source location for error reporting
    struct SourceLocation {
        size_t line;   // 1-based line number
        size_t column; // 1-based column number
        size_t offset; // 0-based byte offset in source

        SourceLocation() : line(1), column(1), offset(0) {}

        SourceLocation(size_t l, size_t c, size_t o) : line(l), column(c), offset(o) {}
    };

    // Token structure
    struct Token {
        TokenType type;
        std::string value;       // The actual text of the token
        SourceLocation location; // Where the token appears in source

        Token() : type(TokenType::UNKNOWN) {}

        Token(TokenType t, const std::string &v, const SourceLocation &loc) : type(t), value(v), location(loc) {}

        // Convenience methods
        bool is(TokenType t) const {
            return type == t;
        }

        bool is_keyword() const;
        bool is_operator() const;
        bool is_literal() const;

        bool is_identifier() const {
            return type == TokenType::IDENTIFIER;
        }

        // Get string representation of token type
        const char *type_name() const;
    };

    // Lexer class - hand-written lexer for BASIC
    class Lexer {
      public:
        Lexer(const std::string &source);
        ~Lexer() = default;

        // Get the next token
        Token next_token();

        // Peek at the next token without consuming it
        Token peek_token(size_t ahead = 0);

        // Get current position in source
        SourceLocation current_location() const {
            return location_;
        }

        // Get/set position for peek operations
        size_t get_pos() const {
            return pos_;
        }

        void set_pos(size_t pos) {
            pos_ = pos;
        }

        SourceLocation get_location() const {
            return location_;
        }

        void set_location(const SourceLocation &loc) {
            location_ = loc;
        }

        // Check if we've reached end of file
        bool at_end() const {
            return pos_ >= source_.length();
        }

        // Reset lexer to beginning of source
        void reset();

      private:
        // Internal token reading (bypasses peek buffer)
        Token read_next_token();

        std::string source_;
        size_t pos_;
        SourceLocation location_;

        // Peek buffer for look-ahead
        static const size_t PEEK_BUFFER_SIZE = 4;
        Token peek_buffer_[PEEK_BUFFER_SIZE];
        size_t peek_count_;

        // Private helper methods
        char peek_char() const;
        char get_char();
        void skip_whitespace();
        void skip_comment();
        Token read_line_number();
        Token read_identifier();
        Token read_string_literal();
        Token read_number();
        Token read_operator_or_punctuation();

        // Number parsing helpers
        Token read_integer();
        Token read_float();
        Token read_hex_number();
        Token read_octal_number();

        // Check if character is valid for identifier
        static bool is_identifier_start(char c);
        static bool is_identifier_char(char c);
        static bool is_digit(char c);
        static bool is_hex_digit(char c);
        static bool is_octal_digit(char c);

        // Keyword lookup
        TokenType keyword_lookup(const std::string &word) const;

        // Update location tracking
        void update_location(char c);

        // Create token at current location
        Token make_token(TokenType type, const std::string &value) const;
    };

} // namespace compiler

#endif // QBCOMPILER_LEXER_H
