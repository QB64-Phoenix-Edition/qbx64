// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "source_location.hpp"
#include <cstdint>
#include <string>
#include <system_error>

namespace QBC {

    // All terminal symbols produced by the lexer. Names use CamelCase per project
    // conventions; ASCII punctuation tokens are named descriptively so the enum
    // reads cleanly at use sites without requiring a comment legend.
    enum class TokenKind : int32_t {
        // ── End-of-input ──────────────────────────────────────────────────────
        Eof = 0,

        // ── Literals ──────────────────────────────────────────────────────────
        IntegerLiteral, // e.g. 42, &H1F, &B1010, &O17
        FloatLiteral,   // e.g. 3.14, 1.5E+10
        StringLiteral,  // e.g. "hello"

        // ── Identifiers ───────────────────────────────────────────────────────
        Identifier,    // plain name (no type suffix)
        FunctionIdent, // name followed by '$', '%', '&', '!', '#'

        // ── Structural ────────────────────────────────────────────────────────
        Newline, // end-of-logical-line (CR, LF, or CRLF)
        Colon,   // ':' statement separator

        // ── Punctuation ───────────────────────────────────────────────────────
        Hash,      // '#'
        LParen,    // '('
        RParen,    // ')'
        Star,      // '*'
        Plus,      // '+'
        Comma,     // ','
        Minus,     // '-'
        Dot,       // '.'
        Slash,     // '/'
        Semicolon, // ';'
        Lt,        // '<'
        Eq,        // '='
        Gt,        // '>'
        Backslash, // '\'  (integer division)
        Caret,     // '^'  (exponentiation)
        Tilde,     // '~'  (unsigned sigil)
        At,        // '@'  (type suffix / address-of in some contexts)
        Ampersand, // '&'  (used raw before H/B/O literals)
        Bang,      // '!'  (single precision type suffix)
        Percent,   // '%'  (integer type suffix)

        // ── Multi-character operators ─────────────────────────────────────────
        LtEq,  // '<='
        GtEq,  // '>='
        NotEq, // '<>'
        Shl,   // _SHL / <<
        Shr,   // _SHR / >>
        Rol,   // _ROL
        Ror,   // _ROR

        // ── QB64 keywords (alphabetical) ──────────────────────────────────────
        KwAlias,
        KwAnd,
        KwAppend,
        KwAny,
        KwAs,
        KwBase,
        KwBeep,
        KwBinary,
        KwByRef,
        KwByVal,
        KwCall,
        KwCalls,
        KwCase,
        KwCdecl,
        KwChain,
        KwChdir,
        KwCircle,
        KwClear,
        KwCls,
        KwClose,
        KwColor,
        KwCommon,
        KwConst,
        KwData,
        KwDeclare,
        KwDef,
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
        KwIoctl,
        KwInteger,
        KwKey,
        KwIs,
        KwKill,
        KwLet,
        KwLprint,
        KwLine,
        KwLocate,
        KwLock,
        KwLocal,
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
        KwOff,
        KwOpen,
        KwOption,
        KwOr,
        KwOut,
        KwOutput,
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
        KwRandom,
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
        ShellHide,
        Smooth,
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
        KwUsing,
        KwView,
        KwWend,
        KwWhile,
        KwWidth,
        KwWindow,
        KwWrite,
        KwXor,

        // ── QB64-extension keywords (prefixed with '_') ────────────────────────
        KwExtAndAlso,     // _ANDALSO
        KwExtOrElse,      // _ORELSE
        KwExtRetain,      // _RETAIN
        KwExtNegate,      // _NEGATE
        KwExtByte,        // _BYTE
        KwExtUnsigned,    // _UNSIGNED
        KwExtOffset,      // _OFFSET
        KwExtFloat,       // _FLOAT
        KwExtDefine,      // _DEFINE
        KwExtBit,         // _BIT
        KwExtInteger64,   // _INTEGER64
        KwExtMem,         // _MEM / related
        KwExtNewImage,    // _NEWIMAGE
        KwExtPutImage,    // _PUTIMAGE
        KwExtSource,      // _SOURCE
        KwExtDest,        // _DEST
        KwExtFreeImage,   // _FREEIMAGE
        KwExtPreserve,    // _PRESERVE
        KwExtTitle,       // _TITLE
        KwExtStartDir,    // _STARTDIR$
        KwExtFileExists,  // _FILEEXISTS
        KwExtDirExists,   // _DIREXISTS
        KwExtEnvironment, // _ENVIRONMENTCOUNT / _ENVIRONMENT$
        KwExtEcho,        // _ECHO
        KwExtKeyDown,     // _KEYDOWN
        KwExtKeyhit,      // _KEYHIT
        KwExtMouseX,      // _MOUSEX / _MOUSEY etc.
        KwExtClipboard,   // _CLIPBOARD$
        KwExtDeflate,     // _DEFLATE$
        KwExtInflate,     // _INFLATE$
        KwExtBase64Enc,   // _BASE64ENCODE$
        KwExtBase64Dec,   // _BASE64DECODE$
        KwExtAligned,     // _ALIGNED (TYPE modifier)
        KwExtPacked,      // _PACKED (TYPE modifier)
        KwExtDynamic,     // _DYNAMIC (TYPE array field modifier)
        KwExtStatic,      // _STATIC (TYPE array field modifier)
        KwExtEnum,        // _ENUM
        KwAssert,         // _ASSERT

        // Dedicated statement-level keywords (no longer fall through KwExtBuiltin).
        KwClip,        // _CLIP
        KwCustomType,  // CUSTOMTYPE
        KwDontWait,    // _DONTWAIT
        KwHide,        // _HIDE
        KwShow,        // _SHOW
        KwLastHandler, // _LASTHANDLER
        KwLibrary,     // LIBRARY
        KwNewHandler,  // _NEWHANDLER
        KwPreserve,    // PRESERVE
        KwSeg,         // SEG

        KwExtBuiltin,  // catch-all for known QBX64 builtin function/variable names
        KwExtReserved, // placeholder for reserved words that are not user identifiers

        // ── Metacommand tokens (preprocessor directives) ──────────────────────
        MetaIf,            // $IF
        MetaElseIf,        // $ELSEIF
        MetaElse,          // $ELSE
        MetaEndIf,         // $ENDIF / $END IF
        MetaInclude,       // $INCLUDE
        MetaIncludeOnce,   // $INCLUDEONCE
        MetaStatic,        // $STATIC
        MetaDynamic,       // $DYNAMIC
        MetaFormat,        // $FORMAT
        MetaChecking,      // $CHECKING
        MetaAsserts,       // $ASSERTS
        MetaConsole,       // $CONSOLE
        MetaScreenhide,    // $SCREENHIDE / $SCREENSHOW
        MetaScreenshow,    // $SCREENSHOW
        MetaResize,        // $RESIZE
        MetaLet,           // $LET
        MetaError,         // $ERROR
        MetaErrorLocation, // $ERRORLOCATION
        MetaColor,         // $COLOR
        MetaExeIcon,       // $EXEICON
        MetaMidiSoundfont, // $MIDISOUNDFONT
        MetaNoPrefix,      // $NOPREFIX
        MetaDebug,         // $DEBUG
        MetaEmbed,         // $EMBED
        MetaUnstable,      // $UNSTABLE
        MetaUseLibrary,    // $USELIBRARY
        MetaVersionInfo,   // $VERSIONINFO
        MetaPrint,         // $PRINT
        MetaAlign,         // $ALIGN
        MetaWarning,       // $WARNING
        LBrace,
        RBrace,
    };

    // Returns a human-readable name for a token kind (for diagnostics / debugging).
    inline std::string_view TokenKindName(TokenKind kind) {
        switch (kind) {
        case TokenKind::Eof:
            return "Eof";
        case TokenKind::IntegerLiteral:
            return "IntegerLiteral";
        case TokenKind::FloatLiteral:
            return "FloatLiteral";
        case TokenKind::StringLiteral:
            return "StringLiteral";
        case TokenKind::Identifier:
            return "Identifier";
        case TokenKind::FunctionIdent:
            return "FunctionIdent";
        case TokenKind::Newline:
            return "Newline";
        case TokenKind::Colon:
            return "Colon";
        case TokenKind::Hash:
            return "Hash";
        case TokenKind::LParen:
            return "LParen";
        case TokenKind::RParen:
            return "RParen";
        case TokenKind::LBrace:
            return "LBrace";
        case TokenKind::RBrace:
            return "RBrace";
        case TokenKind::Star:
            return "Star";
        case TokenKind::Plus:
            return "Plus";
        case TokenKind::Comma:
            return "Comma";
        case TokenKind::Minus:
            return "Minus";
        case TokenKind::Dot:
            return "Dot";
        case TokenKind::Slash:
            return "Slash";
        case TokenKind::Semicolon:
            return "Semicolon";
        case TokenKind::Lt:
            return "Lt";
        case TokenKind::Eq:
            return "Eq";
        case TokenKind::Gt:
            return "Gt";
        case TokenKind::Backslash:
            return "Backslash";
        case TokenKind::Caret:
            return "Caret";
        case TokenKind::Tilde:
            return "Tilde";
        case TokenKind::At:
            return "At";
        case TokenKind::Ampersand:
            return "Ampersand";
        case TokenKind::Bang:
            return "Bang";
        case TokenKind::Percent:
            return "Percent";
        case TokenKind::LtEq:
            return "LtEq";
        case TokenKind::GtEq:
            return "GtEq";
        case TokenKind::NotEq:
            return "NotEq";
        case TokenKind::Shl:
            return "Shl";
        case TokenKind::Shr:
            return "Shr";
        case TokenKind::Rol:
            return "Rol";
        case TokenKind::Ror:
            return "Ror";
        case TokenKind::KwAlias:
            return "KwAlias";
        case TokenKind::KwAnd:
            return "KwAnd";
        case TokenKind::KwAppend:
            return "KwAppend";
        case TokenKind::KwAny:
            return "KwAny";
        case TokenKind::KwAs:
            return "KwAs";
        case TokenKind::KwBase:
            return "KwBase";
        case TokenKind::KwBeep:
            return "KwBeep";
        case TokenKind::KwBinary:
            return "KwBinary";
        case TokenKind::KwByRef:
            return "KwByRef";
        case TokenKind::KwByVal:
            return "KwByVal";
        case TokenKind::KwCall:
            return "KwCall";
        case TokenKind::KwCalls:
            return "KwCalls";
        case TokenKind::KwCase:
            return "KwCase";
        case TokenKind::KwCdecl:
            return "KwCdecl";
        case TokenKind::KwChain:
            return "KwChain";
        case TokenKind::KwChdir:
            return "KwChdir";
        case TokenKind::KwCircle:
            return "KwCircle";
        case TokenKind::KwClear:
            return "KwClear";
        case TokenKind::KwCls:
            return "KwCls";
        case TokenKind::KwClose:
            return "KwClose";
        case TokenKind::KwColor:
            return "KwColor";
        case TokenKind::KwCommon:
            return "KwCommon";
        case TokenKind::KwConst:
            return "KwConst";
        case TokenKind::KwData:
            return "KwData";
        case TokenKind::KwDeclare:
            return "KwDeclare";
        case TokenKind::KwDef:
            return "KwDef";
        case TokenKind::KwDefDbl:
            return "KwDefDbl";
        case TokenKind::KwDefInt:
            return "KwDefInt";
        case TokenKind::KwDefLng:
            return "KwDefLng";
        case TokenKind::KwDefSng:
            return "KwDefSng";
        case TokenKind::KwDefStr:
            return "KwDefStr";
        case TokenKind::KwDim:
            return "KwDim";
        case TokenKind::KwDo:
            return "KwDo";
        case TokenKind::KwDouble:
            return "KwDouble";
        case TokenKind::KwDraw:
            return "KwDraw";
        case TokenKind::KwElse:
            return "KwElse";
        case TokenKind::KwElseIf:
            return "KwElseIf";
        case TokenKind::KwEnd:
            return "KwEnd";
        case TokenKind::KwEnviron:
            return "KwEnviron";
        case TokenKind::KwEqv:
            return "KwEqv";
        case TokenKind::KwErase:
            return "KwErase";
        case TokenKind::KwError:
            return "KwError";
        case TokenKind::KwExit:
            return "KwExit";
        case TokenKind::KwField:
            return "KwField";
        case TokenKind::KwFor:
            return "KwFor";
        case TokenKind::KwFunction:
            return "KwFunction";
        case TokenKind::KwGet:
            return "KwGet";
        case TokenKind::KwGosub:
            return "KwGosub";
        case TokenKind::KwGoto:
            return "KwGoto";
        case TokenKind::KwIf:
            return "KwIf";
        case TokenKind::KwImp:
            return "KwImp";
        case TokenKind::KwInput:
            return "KwInput";
        case TokenKind::KwIoctl:
            return "KwIoctl";
        case TokenKind::KwInteger:
            return "KwInteger";
        case TokenKind::KwKey:
            return "KwKey";
        case TokenKind::KwIs:
            return "KwIs";
        case TokenKind::KwKill:
            return "KwKill";
        case TokenKind::KwLet:
            return "KwLet";
        case TokenKind::KwLprint:
            return "KwLprint";
        case TokenKind::KwLine:
            return "KwLine";
        case TokenKind::KwLocate:
            return "KwLocate";
        case TokenKind::KwLock:
            return "KwLock";
        case TokenKind::KwLong:
            return "KwLong";
        case TokenKind::KwLoop:
            return "KwLoop";
        case TokenKind::KwLset:
            return "KwLset";
        case TokenKind::KwMid:
            return "KwMid";
        case TokenKind::KwMkdir:
            return "KwMkdir";
        case TokenKind::KwMod:
            return "KwMod";
        case TokenKind::KwName:
            return "KwName";
        case TokenKind::KwNext:
            return "KwNext";
        case TokenKind::KwNot:
            return "KwNot";
        case TokenKind::KwOn:
            return "KwOn";
        case TokenKind::KwOff:
            return "KwOff";
        case TokenKind::KwOpen:
            return "KwOpen";
        case TokenKind::KwOption:
            return "KwOption";
        case TokenKind::KwOr:
            return "KwOr";
        case TokenKind::KwOut:
            return "KwOut";
        case TokenKind::KwOutput:
            return "KwOutput";
        case TokenKind::KwPaint:
            return "KwPaint";
        case TokenKind::KwPalette:
            return "KwPalette";
        case TokenKind::KwPcopy:
            return "KwPcopy";
        case TokenKind::KwPen:
            return "KwPen";
        case TokenKind::KwPlay:
            return "KwPlay";
        case TokenKind::KwPoke:
            return "KwPoke";
        case TokenKind::KwPreset:
            return "KwPreset";
        case TokenKind::KwPrint:
            return "KwPrint";
        case TokenKind::KwPset:
            return "KwPset";
        case TokenKind::KwPut:
            return "KwPut";
        case TokenKind::KwRandom:
            return "KwRandom";
        case TokenKind::KwRandomize:
            return "KwRandomize";
        case TokenKind::KwRead:
            return "KwRead";
        case TokenKind::KwRedim:
            return "KwRedim";
        case TokenKind::KwRem:
            return "KwRem";
        case TokenKind::KwRestore:
            return "KwRestore";
        case TokenKind::KwResume:
            return "KwResume";
        case TokenKind::KwReturn:
            return "KwReturn";
        case TokenKind::KwRmdir:
            return "KwRmdir";
        case TokenKind::KwRset:
            return "KwRset";
        case TokenKind::KwRun:
            return "KwRun";
        case TokenKind::KwScreen:
            return "KwScreen";
        case TokenKind::KwSeek:
            return "KwSeek";
        case TokenKind::KwSelect:
            return "KwSelect";
        case TokenKind::KwShared:
            return "KwShared";
        case TokenKind::KwShell:
            return "KwShell";
        case TokenKind::ShellHide:
            return "ShellHide";
        case TokenKind::Smooth:
            return "Smooth";
        case TokenKind::KwSingle:
            return "KwSingle";
        case TokenKind::KwSleep:
            return "KwSleep";
        case TokenKind::KwSound:
            return "KwSound";
        case TokenKind::KwStatic:
            return "KwStatic";
        case TokenKind::KwStep:
            return "KwStep";
        case TokenKind::KwStop:
            return "KwStop";
        case TokenKind::KwString:
            return "KwString";
        case TokenKind::KwSub:
            return "KwSub";
        case TokenKind::KwSwap:
            return "KwSwap";
        case TokenKind::KwSystem:
            return "KwSystem";
        case TokenKind::KwThen:
            return "KwThen";
        case TokenKind::KwTimer:
            return "KwTimer";
        case TokenKind::KwTo:
            return "KwTo";
        case TokenKind::KwType:
            return "KwType";
        case TokenKind::KwUnlock:
            return "KwUnlock";
        case TokenKind::KwUntil:
            return "KwUntil";
        case TokenKind::KwUsing:
            return "KwUsing";
        case TokenKind::KwView:
            return "KwView";
        case TokenKind::KwWend:
            return "KwWend";
        case TokenKind::KwWhile:
            return "KwWhile";
        case TokenKind::KwWidth:
            return "KwWidth";
        case TokenKind::KwWindow:
            return "KwWindow";
        case TokenKind::KwWrite:
            return "KwWrite";
        case TokenKind::KwXor:
            return "KwXor";
        case TokenKind::KwExtAndAlso:
            return "KwExtAndAlso";
        case TokenKind::KwExtOrElse:
            return "KwExtOrElse";
        case TokenKind::KwExtNegate:
            return "KwExtNegate";
        case TokenKind::KwExtByte:
            return "KwExtByte";
        case TokenKind::KwExtUnsigned:
            return "KwExtUnsigned";
        case TokenKind::KwExtOffset:
            return "KwExtOffset";
        case TokenKind::KwExtFloat:
            return "KwExtFloat";
        case TokenKind::KwExtDefine:
            return "KwExtDefine";
        case TokenKind::KwExtBit:
            return "KwExtBit";
        case TokenKind::KwExtInteger64:
            return "KwExtInteger64";
        case TokenKind::KwExtMem:
            return "KwExtMem";
        case TokenKind::KwExtNewImage:
            return "KwExtNewImage";
        case TokenKind::KwExtPutImage:
            return "KwExtPutImage";
        case TokenKind::KwExtSource:
            return "KwExtSource";
        case TokenKind::KwExtDest:
            return "KwExtDest";
        case TokenKind::KwExtFreeImage:
            return "KwExtFreeImage";
        case TokenKind::KwExtPreserve:
            return "KwExtPreserve";
        case TokenKind::KwExtTitle:
            return "KwExtTitle";
        case TokenKind::KwExtStartDir:
            return "KwExtStartDir";
        case TokenKind::KwExtFileExists:
            return "KwExtFileExists";
        case TokenKind::KwExtDirExists:
            return "KwExtDirExists";
        case TokenKind::KwExtEnvironment:
            return "KwExtEnvironment";
        case TokenKind::KwExtEcho:
            return "KwExtEcho";
        case TokenKind::KwExtKeyDown:
            return "KwExtKeyDown";
        case TokenKind::KwExtKeyhit:
            return "KwExtKeyhit";
        case TokenKind::KwExtMouseX:
            return "KwExtMouseX";
        case TokenKind::KwExtClipboard:
            return "KwExtClipboard";
        case TokenKind::KwExtDeflate:
            return "KwExtDeflate";
        case TokenKind::KwExtInflate:
            return "KwExtInflate";
        case TokenKind::KwExtBase64Enc:
            return "KwExtBase64Enc";
        case TokenKind::KwExtBase64Dec:
            return "KwExtBase64Dec";
        case TokenKind::KwExtAligned:
            return "KwExtAligned";
        case TokenKind::KwExtPacked:
            return "KwExtPacked";
        case TokenKind::KwExtDynamic:
            return "KwExtDynamic";
        case TokenKind::KwExtStatic:
            return "KwExtStatic";
        case TokenKind::KwExtEnum:
            return "KwExtEnum";
        case TokenKind::KwAssert:
            return "KwAssert";
        case TokenKind::KwClip:
            return "KwClip";
        case TokenKind::KwCustomType:
            return "KwCustomType";
        case TokenKind::KwDontWait:
            return "KwDontWait";
        case TokenKind::KwHide:
            return "KwHide";
        case TokenKind::KwShow:
            return "KwShow";
        case TokenKind::KwLastHandler:
            return "KwLastHandler";
        case TokenKind::KwLibrary:
            return "KwLibrary";
        case TokenKind::KwLocal:
            return "KwLocal";
        case TokenKind::KwNewHandler:
            return "KwNewHandler";
        case TokenKind::KwPreserve:
            return "KwPreserve";
        case TokenKind::KwExtRetain:
            return "KwExtRetain";
        case TokenKind::KwSeg:
            return "KwSeg";
        case TokenKind::KwExtBuiltin:
            return "KwExtBuiltin";
        case TokenKind::KwExtReserved:
            return "KwExtReserved";
        case TokenKind::MetaIf:
            return "MetaIf";
        case TokenKind::MetaElseIf:
            return "MetaElseIf";
        case TokenKind::MetaElse:
            return "MetaElse";
        case TokenKind::MetaEndIf:
            return "MetaEndIf";
        case TokenKind::MetaInclude:
            return "MetaInclude";
        case TokenKind::MetaIncludeOnce:
            return "MetaIncludeOnce";
        case TokenKind::MetaStatic:
            return "MetaStatic";
        case TokenKind::MetaDynamic:
            return "MetaDynamic";
        case TokenKind::MetaFormat:
            return "MetaFormat";
        case TokenKind::MetaChecking:
            return "MetaChecking";
        case TokenKind::MetaAsserts:
            return "MetaAsserts";
        case TokenKind::MetaConsole:
            return "MetaConsole";
        case TokenKind::MetaScreenhide:
            return "MetaScreenhide";
        case TokenKind::MetaScreenshow:
            return "MetaScreenshow";
        case TokenKind::MetaResize:
            return "MetaResize";
        case TokenKind::MetaLet:
            return "MetaLet";
        case TokenKind::MetaError:
            return "MetaError";
        case TokenKind::MetaErrorLocation:
            return "MetaErrorLocation";
        case TokenKind::MetaColor:
            return "MetaColor";
        case TokenKind::MetaExeIcon:
            return "MetaExeIcon";
        case TokenKind::MetaMidiSoundfont:
            return "MetaMidiSoundfont";
        case TokenKind::MetaNoPrefix:
            return "MetaNoPrefix";
        case TokenKind::MetaDebug:
            return "MetaDebug";
        case TokenKind::MetaEmbed:
            return "MetaEmbed";
        case TokenKind::MetaUnstable:
            return "MetaUnstable";
        case TokenKind::MetaUseLibrary:
            return "MetaUseLibrary";
        case TokenKind::MetaVersionInfo:
            return "MetaVersionInfo";
        case TokenKind::MetaPrint:
            return "MetaPrint";
        case TokenKind::MetaAlign:
            return "MetaAlign";
        case TokenKind::MetaWarning:
            return "MetaWarning";
        }
        return "<unknown-token>";
    }

    // Opaque identifier for a builtin function/variable. The lexer maps the
    // canonical uppercase name to a BuiltinId; later compiler stages dispatch on
    // this integer value instead of doing repeated string comparisons.
    enum class BuiltinId : uint32_t {
        None,
        Absolute,
        ACos,
        ACosh,
        ASin,
        ASinh,
        ATanh,
        Abs,
        AcceptFileDrop,
        WriteFile,
        Adler32,
        AllowFullscreen,
        Fullscreen,
        Alpha,
        Alpha32,
        ArcCot,
        ArcCsc,
        ArcSec,
        Asc,
        Atan2,
        Hypot,
        Atn,
        AutoDisplay,
        Axis,
        BackgroundColor,
        Base64Decode,
        Base64Encode,
        Beep,
        Cls,
        Bin,
        Blend,
        Blink,
        Blue,
        Blue32,
        Brightness32,
        Button,
        ButtonChange,
        CDbl,
        CInt,
        CLng,
        CSng,
        Cast,
        Clamp,
        Ceil,
        Chr,
        ClearColor,
        Command,
        CommandCount,
        ColorChooserDialog,
        CompileDate,
        CompilerVersion,
        CompileTime,
        Console,
        ConsoleCursor,
        ConsoleFont,
        ConsoleInput,
        ConsoleTitle,
        Continue,
        Cinp,
        ControlChr,
        CopyImage,
        CopyPalette,
        CapsLock,
        DefaultColor,
        Cos,
        Cosh,
        Cot,
        Coth,
        Crc32,
        Csc,
        Csch,
        Csrlin,
        Cwd,
        Cvd,
        CvdMbf,
        Cvi,
        Cvl,
        Cvs,
        CvsMbf,
        Cv,
        D2G,
        D2R,
        Date,
        Delay,
        Deflate,
        DepthBuffer,
        DesktopHeight,
        DesktopWidth,
        DesktopRefreshRate,
        Dest,
        Device,
        DeviceInput,
        Devices,
        Dir,
        DirExists,
        Display,
        DisplayOrder,
        DontBlend,
        DroppedFile,
        Echo,
        Embedded,
        Environ,
        EnvironCount,
        Eof,
        Erl,
        Err,
        ErrorFile,
        ErrorLine,
        ErrorMessage,
        Exit,
        Exp,
        FileExists,
        FileAttr,
        Files,
        FilesStmt,
        FillBackground,
        FinishDrop,
        Fix,
        Font,
        FontHeight,
        FontWidth,
        ForegroundColor,
        Fre,
        FreeFile,
        FreeFont,
        FreeImage,
        FreeTimer,
        FullPath,
        G2D,
        G2R,
        Green,
        Green32,
        GlRender,
        Height,
        Hex,
        Hsb32,
        Hsba32,
        Hue32,
        Icon,
        Iif,
        InclErrorFile,
        InclErrorLine,
        Inflate,
        Inkey,
        Inp,
        InputBox,
        InputDollar,
        Ioctl,
        IoctlDollar,
        Instr,
        InstrRev,
        Int,
        KeepBackground,
        KeyClear,
        KeyDown,
        KeyHit,
        LCase,
        LTrim,
        LastAxis,
        LastButton,
        LastWheel,
        Lbound,
        Left,
        Len,
        Limit,
        Line,
        LoadImage,
        LoadFont,
        Loc,
        Lof,
        Lpos,
        Log,
        LogError,
        LogInfo,
        LogMinLevel,
        LogTrace,
        LogWarn,
        MapTriangle,
        MapUnicode,
        Md5,
        Mem,
        MemCopy,
        MemElement,
        MemExists,
        MemFill,
        MemNew,
        MemFree,
        MemGet,
        MemImage,
        MemSound,
        MemPut,
        Bload,
        Bsave,
        Chain,
        Clear,
        MessageBox,
        Max,
        Mid,
        Min,
        MidiSoundBank,
        Mkd,
        MkdMbf,
        Mki,
        Mkl,
        Mks,
        MksMbf,
        MkString,
        MouseButton,
        MouseCursor,
        MouseDisabled,
        MouseHidden,
        MouseHide,
        MouseInput,
        MouseMove,
        MouseMovementX,
        MouseMovementY,
        MouseShow,
        MouseWheel,
        MouseX,
        MouseY,
        Name,
        NewImage,
        NoneValue,
        NotifyPopup,
        NumLock,
        Oct,
        Offset,
        OnlyBackground,
        OpenClient,
        OpenFileDialog,
        OpenHost,
        OperatingSystem,
        PaletteColor,
        Peek,
        Pen,
        Pi,
        PixelSize,
        Point,
        PMap,
        Poke,
        Pos,
        Run,
        Stick,
        Strig,
        PrintImage,
        PrintMode,
        PrintString,
        PrintWidth,
        PutImage,
        R2D,
        R2G,
        RTrim,
        ReadFile,
        Red,
        Red32,
        Resize,
        ResizeHeight,
        ResizeWidth,
        ReadBit,
        Reset,
        ResetBit,
        SetBit,
        ToggleBit,
        Rgb,
        Rgb32,
        Rgba,
        Rgba32,
        Right,
        Randomize,
        Rnd,
        Rol,
        Ror,
        Round,
        Sadd,
        Shl,
        Shr,
        Saturation32,
        SaveImage,
        SaveFileDialog,
        Screen,
        ScreenExists,
        ScreenHide,
        ScreenIcon,
        ScreenImage,
        ScreenMove,
        ScreenPrint,
        Middle,
        ScreenClick,
        ScreenShow,
        ScreenX,
        ScreenY,
        ScrollLock,
        SelectFolderDialog,
        Seek,
        SetAlpha,
        Sec,
        Sinh,
        Sech,
        Tanh,
        Sgn,
        Sha1,
        Sha256,
        Shell,
        ShellHide,
        Signal,
        Smooth,
        Sin,
        SndBal,
        SndClose,
        SndCopy,
        SndGetPos,
        SndLen,
        SndLimit,
        SndLoop,
        SndNew,
        SndOpen,
        SndOpenRaw,
        SndPause,
        SndPaused,
        SndPlay,
        SndPlayCopy,
        SndPlayFile,
        SndPlaying,
        SndRate,
        SndRaw,
        SndRawBatch,
        SndRawDone,
        SndRawLen,
        SndSetPos,
        SndStop,
        SndVol,
        Sleep,
        Sound,
        SoundWait,
        SoundResume,
        Play,
        Wave,
        Source,
        Space,
        Spc,
        Sqrt,
        StartDir,
        Str,
        String,
        Tab,
        Tan,
        Time,
        Timer,
        Title,
        TitleDollar,
        TotalDroppedFiles,
        ToStr,
        Trim,
        StrCmp,
        StrICmp,
        UCase,
        Ubound,
        UCharPos,
        UFontHeight,
        ULineSpacing,
        UPrintString,
        UPrintWidth,
        Uptime,
        Val,
        Varptr,
        VarptrDollar,
        Wait,
        Varseg,
        Wheel,
        Width,
        WindowHandle,
        WindowHasFocus,
        WindowSizeLimit,
        OpenConnection,
        Connected,
        ConnectionAddress,
        StatusCode,
        EncodeURL,
        DecodeURL,
        Clipboard,
        ClipboardImage,
        UEvent,
        SetUEvent,

    // OpenGL immediate-mode commands (first whitelist).
#define QBC_GL_BUILTIN(id, ...) id,
#define QBC_GL_FUNCTION(id, ...) id,
#include "gl_builtins.inc"
#undef QBC_GL_BUILTIN
#undef QBC_GL_FUNCTION
    };

    // A single lexed token, carrying its kind, raw text, and source position.
    struct Token {
        TokenKind kind = TokenKind::Eof;
        BuiltinId builtinId = BuiltinId::None; // Set by the lexer for builtin identifiers
        std::string text;                      // Raw source text of this token
        SourceLocation location;

        // Numeric value (set for IntegerLiteral and FloatLiteral).
        uint64_t intValue = 0;
        long double numericValue = 0.0L;
        bool hadSign = false;      // True if a unary +/- was consumed
        std::string numericSuffix; // E.g. "%" "!" "#" "&" for typed literals
        std::errc radixError{};    // Checked by the parser in numeric contexts

        Token() = default;

        Token(TokenKind k, std::string t, SourceLocation loc) : kind(k), text(std::move(t)), location(std::move(loc)) {}

        [[nodiscard]] bool Is(TokenKind k) const {
            return kind == k;
        }

        [[nodiscard]] bool IsKeyword() const {
            return kind >= TokenKind::KwAlias && kind <= TokenKind::KwXor;
        }

        [[nodiscard]] bool IsExt() const {
            return kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtReserved;
        }

        [[nodiscard]] bool IsMeta() const {
            return kind >= TokenKind::MetaIf && kind <= TokenKind::MetaWarning;
        }

        [[nodiscard]] bool IsEof() const {
            return kind == TokenKind::Eof;
        }

        [[nodiscard]] bool IsNewline() const {
            return kind == TokenKind::Newline;
        }

        [[nodiscard]] bool IsLiteral() const {
            return kind == TokenKind::IntegerLiteral || kind == TokenKind::FloatLiteral || kind == TokenKind::StringLiteral;
        }
    };

} // namespace QBC
