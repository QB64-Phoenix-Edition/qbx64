#pragma once

#include <cstdint>
#include <string>

#include "source_location.hpp"

namespace qbx64 {

// All terminal symbols produced by the lexer. Names use CamelCase per project
// conventions; ASCII punctuation tokens are named descriptively so the enum
// reads cleanly at use sites without requiring a comment legend.
enum class TokenKind : int32_t {
    // ── End-of-input ──────────────────────────────────────────────────────
    Eof = 0,

    // ── Literals ──────────────────────────────────────────────────────────
    IntegerLiteral,     // e.g. 42, &H1F, &B1010, &O17
    FloatLiteral,       // e.g. 3.14, 1.5E+10
    StringLiteral,      // e.g. "hello"

    // ── Identifiers ───────────────────────────────────────────────────────
    Identifier,         // plain name (no type suffix)
    FunctionIdent,      // name followed by '$', '%', '&', '!', '#'

    // ── Structural ────────────────────────────────────────────────────────
    Newline,            // end-of-logical-line (CR, LF, or CRLF)
    Colon,              // ':' statement separator

    // ── Punctuation ───────────────────────────────────────────────────────
    Hash,               // '#'
    LParen,             // '('
    RParen,             // ')'
    Star,               // '*'
    Plus,               // '+'
    Comma,              // ','
    Minus,              // '-'
    Dot,                // '.'
    Slash,              // '/'
    Semicolon,          // ';'
    Lt,                 // '<'
    Eq,                 // '='
    Gt,                 // '>'
    Backslash,          // '\'  (integer division)
    Caret,              // '^'  (exponentiation)
    At,                 // '@'  (type suffix / address-of in some contexts)
    Ampersand,          // '&'  (used raw before H/B/O literals)
    Bang,               // '!'  (single precision type suffix)
    Percent,            // '%'  (integer type suffix)

    // ── Multi-character operators ─────────────────────────────────────────
    LtEq,               // '<='
    GtEq,               // '>='
    NotEq,              // '<>'
    Shl,                // _SHL / <<
    Shr,                // _SHR / >>

    // ── QB64 keywords (alphabetical) ──────────────────────────────────────
    KwAlias,
    KwAnd,
    KwAny,
    KwAs,
    KwBeep,
    KwCall,
    KwCase,
    KwCdecl,
    KwChdir,
    KwCircle,
    KwClear,
    KwClose,
    KwColor,
    KwCommon,
    KwConst,
    KwData,
    KwDeclare,
    KwDefDbl,
    KwDefInt,
    KwDefLng,
    KwDefSng,
    KwDefStr,
    KwDim,
    KwDo,
    KwDouble,
    KwDraw,
    KwElse,
    KwElseIf,
    KwEnd,
    KwEnviron,
    KwEqv,
    KwErase,
    KwError,
    KwExit,
    KwField,
    KwFor,
    KwFunction,
    KwGet,
    KwGosub,
    KwGoto,
    KwIf,
    KwImp,
    KwInput,
    KwInteger,
    KwIs,
    KwKill,
    KwLet,
    KwLine,
    KwLocal,
    KwLock,
    KwLong,
    KwLoop,
    KwLset,
    KwMid,
    KwMkdir,
    KwMod,
    KwName,
    KwNext,
    KwNot,
    KwOn,
    KwOpen,
    KwOption,
    KwOr,
    KwOut,
    KwPaint,
    KwPalette,
    KwPcopy,
    KwPen,
    KwPlay,
    KwPoke,
    KwPreset,
    KwPrint,
    KwPset,
    KwPut,
    KwRandomize,
    KwRead,
    KwRedim,
    KwRem,
    KwRestore,
    KwResume,
    KwReturn,
    KwRmdir,
    KwRset,
    KwRun,
    KwScreen,
    KwSeek,
    KwSelect,
    KwShared,
    KwShell,
    KwSingle,
    KwSleep,
    KwSound,
    KwStatic,
    KwStep,
    KwStop,
    KwString,
    KwSub,
    KwSwap,
    KwSystem,
    KwThen,
    KwTimer,
    KwTo,
    KwType,
    KwUnlock,
    KwUntil,
    KwView,
    KwWend,
    KwWhile,
    KwWidth,
    KwWindow,
    KwWrite,
    KwXor,

    // ── QB64-extension keywords (prefixed with '_') ────────────────────────
    KwExtAndAlso,       // _ANDALSO
    KwExtOrElse,        // _ORELSE
    KwExtByte,          // _BYTE / BYTE
    KwExtUnsigned,      // _UNSIGNED
    KwExtOffset,        // _OFFSET
    KwExtFloat,         // _FLOAT
    KwExtDefine,        // _DEFINE
    KwExtBit,           // _BIT
    KwExtInteger64,     // _INTEGER64
    KwExtMem,           // _MEM / related
    KwExtNewImage,      // _NEWIMAGE
    KwExtPutImage,      // _PUTIMAGE
    KwExtSource,        // _SOURCE
    KwExtDest,          // _DEST
    KwExtFreeImage,     // _FREEIMAGE
    KwExtTitle,         // _TITLE
    KwExtStartDir,      // _STARTDIR$
    KwExtFileExists,    // _FILEEXISTS
    KwExtDirExists,     // _DIREXISTS
    KwExtEnvironment,   // _ENVIRONMENTCOUNT / _ENVIRONMENT$
    KwExtKeyDown,       // _KEYDOWN
    KwExtKeyhit,        // _KEYHIT
    KwExtMouseX,        // _MOUSEX / _MOUSEY etc.
    KwExtClipboard,     // _CLIPBOARD$
    KwExtDeflate,       // _DEFLATE$
    KwExtInflate,       // _INFLATE$
    KwExtBase64Enc,     // _BASE64ENCODE$
    KwExtBase64Dec,     // _BASE64DECODE$

    // ── Metacommand tokens (preprocessor directives) ──────────────────────
    MetaIf,             // $IF
    MetaElseIf,         // $ELSEIF
    MetaElse,           // $ELSE
    MetaEndIf,          // $ENDIF / $END IF
    MetaInclude,        // $INCLUDE
    MetaIncludeOnce,    // $INCLUDEONCE
    MetaStatic,         // $STATIC
    MetaDynamic,        // $DYNAMIC
    MetaChecking,       // $CHECKING
    MetaAsserts,        // $ASSERTS
    MetaConsole,        // $CONSOLE
    MetaScreenhide,     // $SCREENHIDE / $SCREENSHOW
    MetaResize,         // $RESIZE
    MetaLet,            // $LET
    MetaError,          // $ERROR
    MetaColor,          // $COLOR
    MetaExeIcon,        // $EXEICON
    MetaNoPrefix,       // $NOPREFIX
    MetaDebug,          // $DEBUG
    MetaEmbed,          // $EMBED
};

// Returns a human-readable name for a token kind (for diagnostics / debugging).
std::string_view TokenKindName(TokenKind kind);

// A single lexed token, carrying its kind, raw text, and source position.
struct Token {
    TokenKind      kind     = TokenKind::Eof;
    std::string    text;            // Raw source text of this token
    SourceLocation location;

    // Numeric value (set for IntegerLiteral and FloatLiteral).
    long double    numericValue  = 0.0L;
    bool           hadSign       = false;   // True if a unary +/- was consumed
    std::string    numericSuffix;           // E.g. "%" "!" "#" "&" for typed literals

    Token() = default;
    Token(TokenKind k, std::string t, SourceLocation loc)
        : kind(k), text(std::move(t)), location(std::move(loc)) {}

    bool Is(TokenKind k) const { return kind == k; }
    bool IsKeyword()     const { return kind >= TokenKind::KwAlias && kind <= TokenKind::KwXor; }
    bool IsExt()         const { return kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtBase64Dec; }
    bool IsMeta()        const { return kind >= TokenKind::MetaIf && kind <= TokenKind::MetaEmbed; }
    bool IsEof()         const { return kind == TokenKind::Eof; }
    bool IsNewline()     const { return kind == TokenKind::Newline; }
    bool IsLiteral()     const { return kind == TokenKind::IntegerLiteral
                                     || kind == TokenKind::FloatLiteral
                                     || kind == TokenKind::StringLiteral; }
};

} // namespace qbx64
