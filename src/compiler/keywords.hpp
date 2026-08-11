// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// Keyword table and canonical-name helpers.
// This header is independent of the Lexer class so parser/semantic/codegen
// stages can use it without pulling in the full lexer.

#include "../../lib/src/qbx_string_util.hpp"
#include "token.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace QBC {

    enum class KeywordClass : uint8_t {
        None = 0,
        Core = 1,
        Extended = 2,
        Meta = 3,
    };

    // Centralized keyword table. All keyword strings live here and here only.
    inline constexpr std::array<std::pair<std::string_view, TokenKind>, 578> KeywordEntries = {
        std::pair<std::string_view, TokenKind>{"ALIAS", TokenKind::KwAlias},
        std::pair<std::string_view, TokenKind>{"AND", TokenKind::KwAnd},
        std::pair<std::string_view, TokenKind>{"ANY", TokenKind::KwAny},
        std::pair<std::string_view, TokenKind>{"AS", TokenKind::KwAs},
        std::pair<std::string_view, TokenKind>{"BEEP", TokenKind::KwBeep},
        std::pair<std::string_view, TokenKind>{"BYREF", TokenKind::KwByRef},
        std::pair<std::string_view, TokenKind>{"BYVAL", TokenKind::KwByVal},
        std::pair<std::string_view, TokenKind>{"CALL", TokenKind::KwCall},
        std::pair<std::string_view, TokenKind>{"CASE", TokenKind::KwCase},
        std::pair<std::string_view, TokenKind>{"CDECL", TokenKind::KwCdecl},
        std::pair<std::string_view, TokenKind>{"CONST", TokenKind::KwConst},
        std::pair<std::string_view, TokenKind>{"DATA", TokenKind::KwData},
        std::pair<std::string_view, TokenKind>{"DECLARE", TokenKind::KwDeclare},
        std::pair<std::string_view, TokenKind>{"DIM", TokenKind::KwDim},
        std::pair<std::string_view, TokenKind>{"DO", TokenKind::KwDo},
        std::pair<std::string_view, TokenKind>{"CLS", TokenKind::KwCls},
        std::pair<std::string_view, TokenKind>{"ELSE", TokenKind::KwElse},
        std::pair<std::string_view, TokenKind>{"ELSEIF", TokenKind::KwElseIf},
        std::pair<std::string_view, TokenKind>{"END", TokenKind::KwEnd},
        std::pair<std::string_view, TokenKind>{"EQV", TokenKind::KwEqv},
        std::pair<std::string_view, TokenKind>{"ERASE", TokenKind::KwErase},
        std::pair<std::string_view, TokenKind>{"ERROR", TokenKind::KwError},
        std::pair<std::string_view, TokenKind>{"EXIT", TokenKind::KwExit},
        std::pair<std::string_view, TokenKind>{"FOR", TokenKind::KwFor},
        std::pair<std::string_view, TokenKind>{"FUNCTION", TokenKind::KwFunction},
        std::pair<std::string_view, TokenKind>{"GET", TokenKind::KwGet},
        std::pair<std::string_view, TokenKind>{"GOSUB", TokenKind::KwGosub},
        std::pair<std::string_view, TokenKind>{"GOTO", TokenKind::KwGoto},
        std::pair<std::string_view, TokenKind>{"IF", TokenKind::KwIf},
        std::pair<std::string_view, TokenKind>{"IMP", TokenKind::KwImp},
        std::pair<std::string_view, TokenKind>{"INPUT", TokenKind::KwInput},
        std::pair<std::string_view, TokenKind>{"INTEGER", TokenKind::KwInteger},
        std::pair<std::string_view, TokenKind>{"IS", TokenKind::KwIs},
        std::pair<std::string_view, TokenKind>{"LET", TokenKind::KwLet},
        std::pair<std::string_view, TokenKind>{"LINE", TokenKind::KwLine},
        std::pair<std::string_view, TokenKind>{"LONG", TokenKind::KwLong},
        std::pair<std::string_view, TokenKind>{"LOOP", TokenKind::KwLoop},
        std::pair<std::string_view, TokenKind>{"MOD", TokenKind::KwMod},
        std::pair<std::string_view, TokenKind>{"NEXT", TokenKind::KwNext},
        std::pair<std::string_view, TokenKind>{"NOT", TokenKind::KwNot},
        std::pair<std::string_view, TokenKind>{"ON", TokenKind::KwOn},
        std::pair<std::string_view, TokenKind>{"OFF", TokenKind::KwOff},
        std::pair<std::string_view, TokenKind>{"OPEN", TokenKind::KwOpen},
        std::pair<std::string_view, TokenKind>{"OPTION", TokenKind::KwOption},
        std::pair<std::string_view, TokenKind>{"OR", TokenKind::KwOr},
        std::pair<std::string_view, TokenKind>{"PRINT", TokenKind::KwPrint},
        std::pair<std::string_view, TokenKind>{"PUT", TokenKind::KwPut},
        std::pair<std::string_view, TokenKind>{"RANDOMIZE", TokenKind::KwRandomize},
        std::pair<std::string_view, TokenKind>{"READ", TokenKind::KwRead},
        std::pair<std::string_view, TokenKind>{"REDIM", TokenKind::KwRedim},
        std::pair<std::string_view, TokenKind>{"REM", TokenKind::KwRem},
        std::pair<std::string_view, TokenKind>{"RESTORE", TokenKind::KwRestore},
        std::pair<std::string_view, TokenKind>{"RESUME", TokenKind::KwResume},
        std::pair<std::string_view, TokenKind>{"RETURN", TokenKind::KwReturn},
        std::pair<std::string_view, TokenKind>{"SELECT", TokenKind::KwSelect},
        std::pair<std::string_view, TokenKind>{"SHARED", TokenKind::KwShared},
        std::pair<std::string_view, TokenKind>{"SINGLE", TokenKind::KwSingle},
        std::pair<std::string_view, TokenKind>{"SOUND", TokenKind::KwSound},
        std::pair<std::string_view, TokenKind>{"STATIC", TokenKind::KwStatic},
        std::pair<std::string_view, TokenKind>{"STEP", TokenKind::KwStep},
        std::pair<std::string_view, TokenKind>{"STRING", TokenKind::KwString},
        std::pair<std::string_view, TokenKind>{"SUB", TokenKind::KwSub},
        std::pair<std::string_view, TokenKind>{"SWAP", TokenKind::KwSwap},
        std::pair<std::string_view, TokenKind>{"SYSTEM", TokenKind::KwSystem},
        std::pair<std::string_view, TokenKind>{"THEN", TokenKind::KwThen},
        std::pair<std::string_view, TokenKind>{"TO", TokenKind::KwTo},
        std::pair<std::string_view, TokenKind>{"TYPE", TokenKind::KwType},
        std::pair<std::string_view, TokenKind>{"UNTIL", TokenKind::KwUntil},
        std::pair<std::string_view, TokenKind>{"USING", TokenKind::KwUsing},
        std::pair<std::string_view, TokenKind>{"WEND", TokenKind::KwWend},
        std::pair<std::string_view, TokenKind>{"WHILE", TokenKind::KwWhile},
        std::pair<std::string_view, TokenKind>{"XOR", TokenKind::KwXor},
        std::pair<std::string_view, TokenKind>{"DOUBLE", TokenKind::KwDouble},
        std::pair<std::string_view, TokenKind>{"_ANDALSO", TokenKind::KwExtAndAlso},
        std::pair<std::string_view, TokenKind>{"_ORELSE", TokenKind::KwExtOrElse},
        std::pair<std::string_view, TokenKind>{"_NEGATE", TokenKind::KwExtNegate},
        std::pair<std::string_view, TokenKind>{"_BYTE", TokenKind::KwExtByte},
        std::pair<std::string_view, TokenKind>{"_UNSIGNED", TokenKind::KwExtUnsigned},
        std::pair<std::string_view, TokenKind>{"_OFFSET", TokenKind::KwExtOffset},
        std::pair<std::string_view, TokenKind>{"_FLOAT", TokenKind::KwExtFloat},
        std::pair<std::string_view, TokenKind>{"_DEFINE", TokenKind::KwExtDefine},
        std::pair<std::string_view, TokenKind>{"_BIT", TokenKind::KwExtBit},
        std::pair<std::string_view, TokenKind>{"_INTEGER64", TokenKind::KwExtInteger64},
        std::pair<std::string_view, TokenKind>{"_MEM", TokenKind::KwExtMem},
        std::pair<std::string_view, TokenKind>{"_NEWIMAGE", TokenKind::KwExtNewImage},
        std::pair<std::string_view, TokenKind>{"_PUTIMAGE", TokenKind::KwExtPutImage},
        std::pair<std::string_view, TokenKind>{"_SOURCE", TokenKind::KwExtSource},
        std::pair<std::string_view, TokenKind>{"_DEST", TokenKind::KwExtDest},
        std::pair<std::string_view, TokenKind>{"_FREEIMAGE", TokenKind::KwExtFreeImage},
        std::pair<std::string_view, TokenKind>{"_PRESERVE", TokenKind::KwExtPreserve},
        std::pair<std::string_view, TokenKind>{"_TITLE", TokenKind::KwExtTitle},
        std::pair<std::string_view, TokenKind>{"_FILEEXISTS", TokenKind::KwExtFileExists},
        std::pair<std::string_view, TokenKind>{"_DIREXISTS", TokenKind::KwExtDirExists},
        std::pair<std::string_view, TokenKind>{"_KEYDOWN", TokenKind::KwExtKeyDown},
        std::pair<std::string_view, TokenKind>{"_ECHO", TokenKind::KwExtEcho},
        std::pair<std::string_view, TokenKind>{"_KEYHIT", TokenKind::KwExtKeyhit},
        std::pair<std::string_view, TokenKind>{"$IF", TokenKind::MetaIf},
        std::pair<std::string_view, TokenKind>{"$ELSEIF", TokenKind::MetaElseIf},
        std::pair<std::string_view, TokenKind>{"$ELSE", TokenKind::MetaElse},
        std::pair<std::string_view, TokenKind>{"$ENDIF", TokenKind::MetaEndIf},
        std::pair<std::string_view, TokenKind>{"$INCLUDE", TokenKind::MetaInclude},
        std::pair<std::string_view, TokenKind>{"$INCLUDEONCE", TokenKind::MetaIncludeOnce},
        std::pair<std::string_view, TokenKind>{"$STATIC", TokenKind::MetaStatic},
        std::pair<std::string_view, TokenKind>{"$DYNAMIC", TokenKind::MetaDynamic},
        std::pair<std::string_view, TokenKind>{"$FORMAT", TokenKind::MetaFormat},
        std::pair<std::string_view, TokenKind>{"$CHECKING", TokenKind::MetaChecking},
        std::pair<std::string_view, TokenKind>{"$CONSOLE", TokenKind::MetaConsole},
        std::pair<std::string_view, TokenKind>{"$SCREENHIDE", TokenKind::MetaScreenhide},
        std::pair<std::string_view, TokenKind>{"$SCREENSHOW", TokenKind::MetaScreenshow},
        std::pair<std::string_view, TokenKind>{"$RESIZE", TokenKind::MetaResize},
        std::pair<std::string_view, TokenKind>{"$LET", TokenKind::MetaLet},
        std::pair<std::string_view, TokenKind>{"$ERROR", TokenKind::MetaError},
        std::pair<std::string_view, TokenKind>{"$ERRORLOCATION", TokenKind::MetaErrorLocation},
        std::pair<std::string_view, TokenKind>{"$COLOR", TokenKind::MetaColor},
        std::pair<std::string_view, TokenKind>{"$EXEICON", TokenKind::MetaExeIcon},
        std::pair<std::string_view, TokenKind>{"$MIDISOUNDFONT", TokenKind::MetaMidiSoundfont},
        std::pair<std::string_view, TokenKind>{"$NOPREFIX", TokenKind::MetaNoPrefix},
        std::pair<std::string_view, TokenKind>{"$DEBUG", TokenKind::MetaDebug},
        std::pair<std::string_view, TokenKind>{"$EMBED", TokenKind::MetaEmbed},
        std::pair<std::string_view, TokenKind>{"$UNSTABLE", TokenKind::MetaUnstable},
        std::pair<std::string_view, TokenKind>{"$USELIBRARY", TokenKind::MetaUseLibrary},
        std::pair<std::string_view, TokenKind>{"$VERSIONINFO", TokenKind::MetaVersionInfo},
        std::pair<std::string_view, TokenKind>{"$PRINT", TokenKind::MetaPrint},
        std::pair<std::string_view, TokenKind>{"$WARNING", TokenKind::MetaWarning},
        std::pair<std::string_view, TokenKind>{"$ALIGN", TokenKind::MetaAlign},
        std::pair<std::string_view, TokenKind>{"$ASSERTS", TokenKind::MetaAsserts},
        std::pair<std::string_view, TokenKind>{"$END", TokenKind::MetaEndIf},
        std::pair<std::string_view, TokenKind>{"ABS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ABSOLUTE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ACCESS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"APPEND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ASC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ATN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"BASE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"BINARY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"BLOAD", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"BSAVE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CALLS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CDBL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CHAIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CHDIR", TokenKind::KwChdir},
        std::pair<std::string_view, TokenKind>{"CHR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CINT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CIRCLE", TokenKind::KwCircle},
        std::pair<std::string_view, TokenKind>{"CLEAR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CLNG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CLOSE", TokenKind::KwClose},
        std::pair<std::string_view, TokenKind>{"COLOR", TokenKind::KwColor},
        std::pair<std::string_view, TokenKind>{"COM", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"COMMAND$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"COMMON", TokenKind::KwCommon},
        std::pair<std::string_view, TokenKind>{"CONSOLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"COS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CSNG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CSRLIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CUSTOMTYPE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVD", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVDMBF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVI", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"CVSMBF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"DATE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"DEF", TokenKind::KwDef},
        std::pair<std::string_view, TokenKind>{"DEFDBL", TokenKind::KwDefDbl},
        std::pair<std::string_view, TokenKind>{"DEFINT", TokenKind::KwDefInt},
        std::pair<std::string_view, TokenKind>{"DEFLNG", TokenKind::KwDefLng},
        std::pair<std::string_view, TokenKind>{"DEFSNG", TokenKind::KwDefSng},
        std::pair<std::string_view, TokenKind>{"DEFSTR", TokenKind::KwDefStr},
        std::pair<std::string_view, TokenKind>{"DRAW", TokenKind::KwDraw},
        std::pair<std::string_view, TokenKind>{"DYNAMIC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ENDIF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ENVIRON", TokenKind::KwEnviron},
        std::pair<std::string_view, TokenKind>{"ENVIRON$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"EOF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ERDEV", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ERDEV$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ERL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ERR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"EVERYCASE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"EXP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FIELD", TokenKind::KwField},
        std::pair<std::string_view, TokenKind>{"FILEATTR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FILES", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FIX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FRE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FREE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"FREEFILE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"HEX$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INKEY$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INPUT$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INSTR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INTERRUPT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"INTERRUPTX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"IOCTL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"IOCTL$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"KEY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"KILL", TokenKind::KwKill},
        std::pair<std::string_view, TokenKind>{"LBOUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LCASE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LEFT$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LIBRARY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LIST", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LOC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LOCATE", TokenKind::KwLocate},
        std::pair<std::string_view, TokenKind>{"LOCK", TokenKind::KwLock},
        std::pair<std::string_view, TokenKind>{"LOF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LOG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LPOS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LPRINT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"LSET", TokenKind::KwLset},
        std::pair<std::string_view, TokenKind>{"LTRIM$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MID$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKD$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKDIR", TokenKind::KwMkdir},
        std::pair<std::string_view, TokenKind>{"MKDMBF$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKI$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKL$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKS$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"MKSMBF$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"NAME", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"OCT$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"OFF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"ONLY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"OUT", TokenKind::KwOut},
        std::pair<std::string_view, TokenKind>{"OUTPUT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"PAINT", TokenKind::KwPaint},
        std::pair<std::string_view, TokenKind>{"PALETTE", TokenKind::KwPalette},
        std::pair<std::string_view, TokenKind>{"PCOPY", TokenKind::KwPcopy},
        std::pair<std::string_view, TokenKind>{"PEEK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"PEN", TokenKind::KwPen},
        std::pair<std::string_view, TokenKind>{"PLAY", TokenKind::KwPlay},
        std::pair<std::string_view, TokenKind>{"PMAP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"POINT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"POKE", TokenKind::KwPoke},
        std::pair<std::string_view, TokenKind>{"POS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"PRESET", TokenKind::KwPreset},
        std::pair<std::string_view, TokenKind>{"PSET", TokenKind::KwPset},
        std::pair<std::string_view, TokenKind>{"RANDOM", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"RESET", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"RIGHT$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"RMDIR", TokenKind::KwRmdir},
        std::pair<std::string_view, TokenKind>{"RND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"RSET", TokenKind::KwRset},
        std::pair<std::string_view, TokenKind>{"RTRIM$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"RUN", TokenKind::KwRun},
        std::pair<std::string_view, TokenKind>{"SADD", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SCREEN", TokenKind::KwScreen},
        std::pair<std::string_view, TokenKind>{"SEEK", TokenKind::KwSeek},
        std::pair<std::string_view, TokenKind>{"SEG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SETMEM", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SGN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SHELL", TokenKind::KwShell},
        std::pair<std::string_view, TokenKind>{"SIGNAL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SLEEP", TokenKind::KwSleep},
        std::pair<std::string_view, TokenKind>{"SMOOTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SPACE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SPC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"SQR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"STICK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"STOP", TokenKind::KwStop},
        std::pair<std::string_view, TokenKind>{"STR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"STRETCH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"STRIG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"STRING$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TAB", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TAN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TIME$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TIMER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TROFF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"TRON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"UBOUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"UCASE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"UEVENT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"UNLOCK", TokenKind::KwUnlock},
        std::pair<std::string_view, TokenKind>{"VAL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"VARPTR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"VARPTR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"VARSEG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"VIEW", TokenKind::KwView},
        std::pair<std::string_view, TokenKind>{"WAIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"WIDTH", TokenKind::KwWidth},
        std::pair<std::string_view, TokenKind>{"WINDOW", TokenKind::KwWindow},
        std::pair<std::string_view, TokenKind>{"WRITE", TokenKind::KwWrite},
        std::pair<std::string_view, TokenKind>{"_ACCEPTFILEDROP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ACOS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ACOSH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ADLER32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ALL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ALLOWFULLSCREEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ALPHA", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ALPHA32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ANTICLOCKWISE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ARCCOT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ARCCSC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ARCSEC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ASIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ASINH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ASSERT", TokenKind::KwAssert},
        std::pair<std::string_view, TokenKind>{"_ATAN2", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ATANH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_AUTO", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_AUTODISPLAY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_AXIS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BACKGROUNDCOLOR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BASE64DECODE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BASE64ENCODE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BEHIND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BIN$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BLEND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BLINK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BLUE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BLUE32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BRIGHTNESS32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BUTTON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_BUTTONCHANGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CAPSLOCK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CAST", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CEIL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CINP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLAMP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLEAR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLEARCOLOR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLIP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLIPBOARD$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLIPBOARDIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CLOCKWISE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COLORCHOOSERDIALOG", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COMMANDCOUNT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COMPILEDATE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COMPILERVERSION$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COMPILETIME$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONNECTED", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONNECTIONADDRESS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONNECTIONADDRESS$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONSOLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONSOLECURSOR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONSOLEFONT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONSOLEINPUT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONSOLETITLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONTINUE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CONTROLCHR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COPYIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COPYPALETTE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COSH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_COTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CRC32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CSC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CSCH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CV", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_CWD$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_D2G", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_D2R", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DECODEURL$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEFAULTCOLOR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEFLATE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DELAY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEPTHBUFFER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DESKTOPHEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DESKTOPWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEVICE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEVICEINPUT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DEVICES", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DIR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DISPLAY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DISPLAYORDER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DONTBLEND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DONTWAIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DROPPEDFILE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_DROPPEDFILE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_EMBEDDED$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ENCODEURL$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ENVIRONCOUNT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ERRORLINE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ERRORMESSAGE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_EXIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_EXPLICIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_EXPLICITARRAY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FILES$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FILLBACKGROUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FINISHDROP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FONT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FONTHEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FONTWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FPS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FREEFONT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FREETIMER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FULLPATH$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_FULLSCREEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_G2D", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_G2R", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_GREEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_GREEN32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HARDWARE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HARDWARE1", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HIDE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HSB32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HSBA32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HUE32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_HYPOT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ICON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_IIF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_INCLERRORFILE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_INCLERRORLINE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_INFLATE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_INPUTBOX$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_INSTRREV", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_KEEPBACKGROUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_KEYCLEAR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LASTAXIS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LASTBUTTON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LASTHANDLER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LASTWHEEL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LIMIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOADFONT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOADIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOGERROR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOGINFO", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOGMINLEVEL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOGTRACE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOGWARN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_LOCAL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MAPTRIANGLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MAPUNICODE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MAX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MD5$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMCOPY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMELEMENT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMEXISTS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMFILL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMFREE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMGET", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMNEW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMPUT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MEMSOUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MESSAGEBOX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MIDDLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MIDISOUNDBANK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MK$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEBUTTON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEHIDDEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEHIDE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEINPUT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVEMENTX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEMOVEMENTY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSESHOW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEWHEEL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_MOUSEY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_NEWHANDLER", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_NONE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_NOTIFYPOPUP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_NUMLOCK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OFF", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ONLY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ONLYBACKGROUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ONTOP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OPENCLIENT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OPENCONNECTION", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OPENFILEDIALOG$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OPENHOST", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_OS$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PALETTECOLOR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PI", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PIXELSIZE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PRINTIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PRINTMODE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PRINTSTRING", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_PRINTWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_R2D", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_R2G", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_READBIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_READFILE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RED", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RED32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RESETBIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RESIZE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RESIZEHEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RESIZEWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RETAIN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RGB", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RGB32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RGBA", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_RGBA32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ROL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ROR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ROUND", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SATURATION32", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SAVEFILEDIALOG$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SAVEIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCALEDHEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCALEDWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENCLICK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENEXISTS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENHIDE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENICON", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENIMAGE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENMOVE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENPRINT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENSHOW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENX", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCREENY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SCROLLLOCK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SEAMLESS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SEC", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SECH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SELECTFOLDERDIALOG$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SETALPHA", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SETBIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SHELLHIDE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SHL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SHOW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SHR", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SINH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SMOOTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SMOOTHSHRUNK", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SMOOTHSTRETCHED", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDBAL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDCLOSE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDCOPY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDGETPOS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDLEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDLIMIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDLOOP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDNEW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDOPEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDOPENRAW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPAUSE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPAUSED", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPLAY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYCOPY", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYFILE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDPLAYING", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDRATE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDRAW", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDRAWBATCH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDRAWDONE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDRAWLEN", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDSETPOS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDSTOP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SNDVOL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SOFTWARE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_SQUAREPIXELS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_STARTDIR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_STATUSCODE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_STRCMP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_STRETCH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_STRICMP", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TANH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TITLE$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TOGGLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TOGGLEBIT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TOSTR$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TOTALDROPPEDFILES", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_TRIM$", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_UCHARPOS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_UFONTHEIGHT", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ULINESPACING", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_UPRINTSTRING", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_UPRINTWIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WAVE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WHEEL", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WIDTH", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WINDOWHANDLE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WINDOWHASFOCUS", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_WRITEFILE", TokenKind::KwExtBuiltin},
        std::pair<std::string_view, TokenKind>{"_ALIGNED", TokenKind::KwExtAligned},
        std::pair<std::string_view, TokenKind>{"_PACKED", TokenKind::KwExtPacked}};

    [[nodiscard]] constexpr const char *KeywordName(TokenKind kind) {
        switch (kind) {
        case TokenKind::KwAlias:
            return "ALIAS";
        case TokenKind::KwAnd:
            return "AND";
        case TokenKind::KwAny:
            return "ANY";
        case TokenKind::KwAs:
            return "AS";
        case TokenKind::KwBeep:
            return "BEEP";
        case TokenKind::KwByRef:
            return "BYREF";
        case TokenKind::KwByVal:
            return "BYVAL";
        case TokenKind::KwCall:
            return "CALL";
        case TokenKind::KwCase:
            return "CASE";
        case TokenKind::KwCdecl:
            return "CDECL";
        case TokenKind::KwChdir:
            return "CHDIR";
        case TokenKind::KwCircle:
            return "CIRCLE";
        case TokenKind::KwClose:
            return "CLOSE";
        case TokenKind::KwCls:
            return "CLS";
        case TokenKind::KwColor:
            return "COLOR";
        case TokenKind::KwCommon:
            return "COMMON";
        case TokenKind::KwConst:
            return "CONST";
        case TokenKind::KwData:
            return "DATA";
        case TokenKind::KwDeclare:
            return "DECLARE";
        case TokenKind::KwDef:
            return "DEF";
        case TokenKind::KwDefDbl:
            return "DEFDBL";
        case TokenKind::KwDefInt:
            return "DEFINT";
        case TokenKind::KwDefLng:
            return "DEFLNG";
        case TokenKind::KwDefSng:
            return "DEFSNG";
        case TokenKind::KwDefStr:
            return "DEFSTR";
        case TokenKind::KwDim:
            return "DIM";
        case TokenKind::KwDo:
            return "DO";
        case TokenKind::KwDouble:
            return "DOUBLE";
        case TokenKind::KwDraw:
            return "DRAW";
        case TokenKind::KwElse:
            return "ELSE";
        case TokenKind::KwElseIf:
            return "ELSEIF";
        case TokenKind::KwEnd:
            return "END";
        case TokenKind::KwEnviron:
            return "ENVIRON";
        case TokenKind::KwEqv:
            return "EQV";
        case TokenKind::KwErase:
            return "ERASE";
        case TokenKind::KwError:
            return "ERROR";
        case TokenKind::KwExit:
            return "EXIT";
        case TokenKind::KwExtAndAlso:
            return "_ANDALSO";
        case TokenKind::KwAssert:
            return "_ASSERT";
        case TokenKind::KwExtBit:
            return "_BIT";
        case TokenKind::KwExtByte:
            return "_BYTE";
        case TokenKind::KwExtAligned:
            return "_ALIGNED";
        case TokenKind::KwExtPacked:
            return "_PACKED";
        case TokenKind::KwExtDefine:
            return "_DEFINE";
        case TokenKind::KwExtDest:
            return "_DEST";
        case TokenKind::KwExtDirExists:
            return "_DIREXISTS";
        case TokenKind::KwExtEcho:
            return "_ECHO";
        case TokenKind::KwExtFileExists:
            return "_FILEEXISTS";
        case TokenKind::KwExtFloat:
            return "_FLOAT";
        case TokenKind::KwExtFreeImage:
            return "_FREEIMAGE";
        case TokenKind::KwExtInteger64:
            return "_INTEGER64";
        case TokenKind::KwExtKeyDown:
            return "_KEYDOWN";
        case TokenKind::KwExtKeyhit:
            return "_KEYHIT";
        case TokenKind::KwExtMem:
            return "_MEM";
        case TokenKind::KwExtNegate:
            return "_NEGATE";
        case TokenKind::KwExtNewImage:
            return "_NEWIMAGE";
        case TokenKind::KwExtOffset:
            return "_OFFSET";
        case TokenKind::KwExtOrElse:
            return "_ORELSE";
        case TokenKind::KwExtPreserve:
            return "_PRESERVE";
        case TokenKind::KwExtPutImage:
            return "_PUTIMAGE";
        case TokenKind::KwExtSource:
            return "_SOURCE";
        case TokenKind::KwExtTitle:
            return "_TITLE";
        case TokenKind::KwExtUnsigned:
            return "_UNSIGNED";
        case TokenKind::KwField:
            return "FIELD";
        case TokenKind::KwFor:
            return "FOR";
        case TokenKind::KwFunction:
            return "FUNCTION";
        case TokenKind::KwGet:
            return "GET";
        case TokenKind::KwGosub:
            return "GOSUB";
        case TokenKind::KwGoto:
            return "GOTO";
        case TokenKind::KwIf:
            return "IF";
        case TokenKind::KwImp:
            return "IMP";
        case TokenKind::KwInput:
            return "INPUT";
        case TokenKind::KwInteger:
            return "INTEGER";
        case TokenKind::KwIs:
            return "IS";
        case TokenKind::KwKill:
            return "KILL";
        case TokenKind::KwLet:
            return "LET";
        case TokenKind::KwLine:
            return "LINE";
        case TokenKind::KwLocate:
            return "LOCATE";
        case TokenKind::KwLock:
            return "LOCK";
        case TokenKind::KwLong:
            return "LONG";
        case TokenKind::KwLoop:
            return "LOOP";
        case TokenKind::KwLset:
            return "LSET";
        case TokenKind::KwMkdir:
            return "MKDIR";
        case TokenKind::KwMod:
            return "MOD";
        case TokenKind::KwNext:
            return "NEXT";
        case TokenKind::KwNot:
            return "NOT";
        case TokenKind::KwOn:
            return "ON";
        case TokenKind::KwOff:
            return "OFF";
        case TokenKind::KwOpen:
            return "OPEN";
        case TokenKind::KwOption:
            return "OPTION";
        case TokenKind::KwOr:
            return "OR";
        case TokenKind::KwOut:
            return "OUT";
        case TokenKind::KwPaint:
            return "PAINT";
        case TokenKind::KwPalette:
            return "PALETTE";
        case TokenKind::KwPcopy:
            return "PCOPY";
        case TokenKind::KwPen:
            return "PEN";
        case TokenKind::KwPlay:
            return "PLAY";
        case TokenKind::KwPoke:
            return "POKE";
        case TokenKind::KwPreset:
            return "PRESET";
        case TokenKind::KwPrint:
            return "PRINT";
        case TokenKind::KwPset:
            return "PSET";
        case TokenKind::KwPut:
            return "PUT";
        case TokenKind::KwRandomize:
            return "RANDOMIZE";
        case TokenKind::KwRead:
            return "READ";
        case TokenKind::KwRedim:
            return "REDIM";
        case TokenKind::KwRem:
            return "REM";
        case TokenKind::KwRestore:
            return "RESTORE";
        case TokenKind::KwResume:
            return "RESUME";
        case TokenKind::KwReturn:
            return "RETURN";
        case TokenKind::KwRmdir:
            return "RMDIR";
        case TokenKind::KwRset:
            return "RSET";
        case TokenKind::KwRun:
            return "RUN";
        case TokenKind::KwScreen:
            return "SCREEN";
        case TokenKind::KwSeek:
            return "SEEK";
        case TokenKind::KwSelect:
            return "SELECT";
        case TokenKind::KwShared:
            return "SHARED";
        case TokenKind::KwShell:
            return "SHELL";
        case TokenKind::KwSingle:
            return "SINGLE";
        case TokenKind::KwSleep:
            return "SLEEP";
        case TokenKind::KwSound:
            return "SOUND";
        case TokenKind::KwStatic:
            return "STATIC";
        case TokenKind::KwStep:
            return "STEP";
        case TokenKind::KwStop:
            return "STOP";
        case TokenKind::KwString:
            return "STRING";
        case TokenKind::KwSub:
            return "SUB";
        case TokenKind::KwSwap:
            return "SWAP";
        case TokenKind::KwSystem:
            return "SYSTEM";
        case TokenKind::KwThen:
            return "THEN";
        case TokenKind::KwTo:
            return "TO";
        case TokenKind::KwType:
            return "TYPE";
        case TokenKind::KwUnlock:
            return "UNLOCK";
        case TokenKind::KwUntil:
            return "UNTIL";
        case TokenKind::KwUsing:
            return "USING";
        case TokenKind::KwView:
            return "VIEW";
        case TokenKind::KwWend:
            return "WEND";
        case TokenKind::KwWhile:
            return "WHILE";
        case TokenKind::KwWidth:
            return "WIDTH";
        case TokenKind::KwWindow:
            return "WINDOW";
        case TokenKind::KwWrite:
            return "WRITE";
        case TokenKind::KwXor:
            return "XOR";
        case TokenKind::MetaAsserts:
            return "$ASSERTS";
        case TokenKind::MetaChecking:
            return "$CHECKING";
        case TokenKind::MetaColor:
            return "$COLOR";
        case TokenKind::MetaConsole:
            return "$CONSOLE";
        case TokenKind::MetaDebug:
            return "$DEBUG";
        case TokenKind::MetaDynamic:
            return "$DYNAMIC";
        case TokenKind::MetaElse:
            return "$ELSE";
        case TokenKind::MetaElseIf:
            return "$ELSEIF";
        case TokenKind::MetaEmbed:
            return "$EMBED";
        case TokenKind::MetaError:
            return "$ERROR";
        case TokenKind::MetaErrorLocation:
            return "$ERRORLOCATION";
        case TokenKind::MetaExeIcon:
            return "$EXEICON";
        case TokenKind::MetaFormat:
            return "$FORMAT";
        case TokenKind::MetaIf:
            return "$IF";
        case TokenKind::MetaInclude:
            return "$INCLUDE";
        case TokenKind::MetaIncludeOnce:
            return "$INCLUDEONCE";
        case TokenKind::MetaLet:
            return "$LET";
        case TokenKind::MetaMidiSoundfont:
            return "$MIDISOUNDFONT";
        case TokenKind::MetaNoPrefix:
            return "$NOPREFIX";
        case TokenKind::MetaResize:
            return "$RESIZE";
        case TokenKind::MetaScreenhide:
            return "$SCREENHIDE";
        case TokenKind::MetaScreenshow:
            return "$SCREENSHOW";
        case TokenKind::MetaStatic:
            return "$STATIC";
        case TokenKind::MetaUnstable:
            return "$UNSTABLE";
        case TokenKind::MetaUseLibrary:
            return "$USELIBRARY";
        case TokenKind::MetaVersionInfo:
            return "$VERSIONINFO";
        case TokenKind::MetaPrint:
            return "$PRINT";
        case TokenKind::MetaAlign:
            return "$ALIGN";
        case TokenKind::MetaWarning:
            return "$WARNING";
        case TokenKind::MetaEndIf:
            return "$ENDIF";
        default:
            return nullptr;
        }
    }

    // Returns the canonical keyword text with a leading '$' stripped (used for
    // metacommands that are parsed after the '$' prefix is removed).
    [[nodiscard]] constexpr const char *KeywordNameNoDollar(TokenKind kind) {
        const char *name = KeywordName(kind);
        if (name && name[0] == '$') {
            return name + 1;
        }
        return name;
    }

    [[nodiscard]] inline TokenKind KeywordFromName(std::string_view upper) {
        static const std::unordered_map<std::string_view, TokenKind> table = [] {
            std::unordered_map<std::string_view, TokenKind> m;
            m.reserve(KeywordEntries.size());
            for (const auto &[text, kind] : KeywordEntries) {
                m.emplace(text, kind);
            }
            return m;
        }();

        auto it = table.find(upper);
        if (it == table.end()) {
            return TokenKind::Identifier;
        }
        return it->second;
    }

    inline KeywordClass ClassifyWord(std::string_view word) {
        std::string_view trimmed = QBX::String::Trim(word);
        if (trimmed.empty()) {
            return KeywordClass::None;
        }

        std::string upper = QBX::String::ToUpper(trimmed);
        TokenKind kind = KeywordFromName(upper);
        if (kind >= TokenKind::KwAlias && kind <= TokenKind::KwXor) {
            return KeywordClass::Core;
        }
        if (kind >= TokenKind::KwExtAndAlso && kind <= TokenKind::KwExtReserved) {
            return KeywordClass::Extended;
        }
        if (kind >= TokenKind::MetaIf && kind <= TokenKind::MetaVersionInfo) {
            return KeywordClass::Meta;
        }
        return KeywordClass::None;
    }

    // Convenience alias for the Lexer.
    [[nodiscard]] inline TokenKind LookupKeyword(std::string_view upper) {
        return KeywordFromName(upper);
    }

} // namespace QBC

#include "keyword_constants.hpp"
