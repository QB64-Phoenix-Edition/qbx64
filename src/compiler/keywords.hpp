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

// Single source of truth for keyword/builtin/metacommand spellings.
// Each entry is (TokenKind, constant-name, text).
#define QBC_KEYWORD_LIST(X)                                                                                                                                    \
    X(TokenKind::KwAlias, K_ALIAS, "ALIAS")                                                                                                                    \
    X(TokenKind::KwAnd, K_AND, "AND")                                                                                                                          \
    X(TokenKind::KwAny, K_ANY, "ANY")                                                                                                                          \
    X(TokenKind::KwAs, K_AS, "AS")                                                                                                                             \
    X(TokenKind::KwBeep, K_BEEP, "BEEP")                                                                                                                       \
    X(TokenKind::KwByRef, K_BYREF, "BYREF")                                                                                                                    \
    X(TokenKind::KwByVal, K_BYVAL, "BYVAL")                                                                                                                    \
    X(TokenKind::KwCall, K_CALL, "CALL")                                                                                                                       \
    X(TokenKind::KwCase, K_CASE, "CASE")                                                                                                                       \
    X(TokenKind::KwCdecl, K_CDECL, "CDECL")                                                                                                                    \
    X(TokenKind::KwConst, K_CONST, "CONST")                                                                                                                    \
    X(TokenKind::KwData, K_DATA, "DATA")                                                                                                                       \
    X(TokenKind::KwDeclare, K_DECLARE, "DECLARE")                                                                                                              \
    X(TokenKind::KwDim, K_DIM, "DIM")                                                                                                                          \
    X(TokenKind::KwDo, K_DO, "DO")                                                                                                                             \
    X(TokenKind::KwCls, K_CLS, "CLS")                                                                                                                          \
    X(TokenKind::KwElse, K_ELSE, "ELSE")                                                                                                                       \
    X(TokenKind::KwElseIf, K_ELSEIF, "ELSEIF")                                                                                                                 \
    X(TokenKind::KwEnd, K_END, "END")                                                                                                                          \
    X(TokenKind::KwEqv, K_EQV, "EQV")                                                                                                                          \
    X(TokenKind::KwErase, K_ERASE, "ERASE")                                                                                                                    \
    X(TokenKind::KwError, K_ERROR, "ERROR")                                                                                                                    \
    X(TokenKind::KwExit, K_EXIT, "EXIT")                                                                                                                       \
    X(TokenKind::KwFor, K_FOR, "FOR")                                                                                                                          \
    X(TokenKind::KwFunction, K_FUNCTION, "FUNCTION")                                                                                                           \
    X(TokenKind::KwGet, K_GET, "GET")                                                                                                                          \
    X(TokenKind::KwGosub, K_GOSUB, "GOSUB")                                                                                                                    \
    X(TokenKind::KwGoto, K_GOTO, "GOTO")                                                                                                                       \
    X(TokenKind::KwIf, K_IF, "IF")                                                                                                                             \
    X(TokenKind::KwImp, K_IMP, "IMP")                                                                                                                          \
    X(TokenKind::KwInput, K_INPUT, "INPUT")                                                                                                                    \
    X(TokenKind::KwInteger, K_INTEGER, "INTEGER")                                                                                                              \
    X(TokenKind::KwIs, K_IS, "IS")                                                                                                                             \
    X(TokenKind::KwLet, K_LET, "LET")                                                                                                                          \
    X(TokenKind::KwLine, K_LINE, "LINE")                                                                                                                       \
    X(TokenKind::KwLong, K_LONG, "LONG")                                                                                                                       \
    X(TokenKind::KwLoop, K_LOOP, "LOOP")                                                                                                                       \
    X(TokenKind::KwMod, K_MOD, "MOD")                                                                                                                          \
    X(TokenKind::KwNext, K_NEXT, "NEXT")                                                                                                                       \
    X(TokenKind::KwNot, K_NOT, "NOT")                                                                                                                          \
    X(TokenKind::KwOn, K_ON, "ON")                                                                                                                             \
    X(TokenKind::KwOff, K_OFF, "OFF")                                                                                                                          \
    X(TokenKind::KwOpen, K_OPEN, "OPEN")                                                                                                                       \
    X(TokenKind::KwOption, K_OPTION, "OPTION")                                                                                                                 \
    X(TokenKind::KwOr, K_OR, "OR")                                                                                                                             \
    X(TokenKind::KwPrint, K_PRINT, "PRINT")                                                                                                                    \
    X(TokenKind::KwPut, K_PUT, "PUT")                                                                                                                          \
    X(TokenKind::KwRandomize, K_RANDOMIZE, "RANDOMIZE")                                                                                                        \
    X(TokenKind::KwRead, K_READ, "READ")                                                                                                                       \
    X(TokenKind::KwRedim, K_REDIM, "REDIM")                                                                                                                    \
    X(TokenKind::KwRem, K_REM, "REM")                                                                                                                          \
    X(TokenKind::KwRestore, K_RESTORE, "RESTORE")                                                                                                              \
    X(TokenKind::KwResume, K_RESUME, "RESUME")                                                                                                                 \
    X(TokenKind::KwReturn, K_RETURN, "RETURN")                                                                                                                 \
    X(TokenKind::KwSelect, K_SELECT, "SELECT")                                                                                                                 \
    X(TokenKind::KwShared, K_SHARED, "SHARED")                                                                                                                 \
    X(TokenKind::KwSingle, K_SINGLE, "SINGLE")                                                                                                                 \
    X(TokenKind::KwSound, K_SOUND, "SOUND")                                                                                                                    \
    X(TokenKind::KwStatic, K_STATIC, "STATIC")                                                                                                                 \
    X(TokenKind::KwStep, K_STEP, "STEP")                                                                                                                       \
    X(TokenKind::KwString, K_STRING, "STRING")                                                                                                                 \
    X(TokenKind::KwSub, K_SUB, "SUB")                                                                                                                          \
    X(TokenKind::KwSwap, K_SWAP, "SWAP")                                                                                                                       \
    X(TokenKind::KwSystem, K_SYSTEM, "SYSTEM")                                                                                                                 \
    X(TokenKind::KwThen, K_THEN, "THEN")                                                                                                                       \
    X(TokenKind::KwTo, K_TO, "TO")                                                                                                                             \
    X(TokenKind::KwType, K_TYPE, "TYPE")                                                                                                                       \
    X(TokenKind::KwUntil, K_UNTIL, "UNTIL")                                                                                                                    \
    X(TokenKind::KwUsing, K_USING, "USING")                                                                                                                    \
    X(TokenKind::KwWend, K_WEND, "WEND")                                                                                                                       \
    X(TokenKind::KwWhile, K_WHILE, "WHILE")                                                                                                                    \
    X(TokenKind::KwXor, K_XOR, "XOR")                                                                                                                          \
    X(TokenKind::KwDouble, K_DOUBLE, "DOUBLE")                                                                                                                 \
    X(TokenKind::KwExtAndAlso, K__ANDALSO, "_ANDALSO")                                                                                                         \
    X(TokenKind::KwExtOrElse, K__ORELSE, "_ORELSE")                                                                                                            \
    X(TokenKind::KwExtNegate, K__NEGATE, "_NEGATE")                                                                                                            \
    X(TokenKind::KwExtByte, K__BYTE, "_BYTE")                                                                                                                  \
    X(TokenKind::KwExtUnsigned, K__UNSIGNED, "_UNSIGNED")                                                                                                      \
    X(TokenKind::KwExtOffset, K__OFFSET, "_OFFSET")                                                                                                            \
    X(TokenKind::KwExtFloat, K__FLOAT, "_FLOAT")                                                                                                               \
    X(TokenKind::KwExtDefine, K__DEFINE, "_DEFINE")                                                                                                            \
    X(TokenKind::KwExtBit, K__BIT, "_BIT")                                                                                                                     \
    X(TokenKind::KwExtInteger64, K__INTEGER64, "_INTEGER64")                                                                                                   \
    X(TokenKind::KwExtMem, K__MEM, "_MEM")                                                                                                                     \
    X(TokenKind::KwExtNewImage, K__NEWIMAGE, "_NEWIMAGE")                                                                                                      \
    X(TokenKind::KwExtPutImage, K__PUTIMAGE, "_PUTIMAGE")                                                                                                      \
    X(TokenKind::KwExtSource, K__SOURCE, "_SOURCE")                                                                                                            \
    X(TokenKind::KwExtDest, K__DEST, "_DEST")                                                                                                                  \
    X(TokenKind::KwExtFreeImage, K__FREEIMAGE, "_FREEIMAGE")                                                                                                   \
    X(TokenKind::KwExtPreserve, K__PRESERVE, "_PRESERVE")                                                                                                      \
    X(TokenKind::KwExtTitle, K__TITLE, "_TITLE")                                                                                                               \
    X(TokenKind::KwExtFileExists, K__FILEEXISTS, "_FILEEXISTS")                                                                                                \
    X(TokenKind::KwExtDirExists, K__DIREXISTS, "_DIREXISTS")                                                                                                   \
    X(TokenKind::KwExtKeyDown, K__KEYDOWN, "_KEYDOWN")                                                                                                         \
    X(TokenKind::KwExtEcho, K__ECHO, "_ECHO")                                                                                                                  \
    X(TokenKind::KwExtKeyhit, K__KEYHIT, "_KEYHIT")                                                                                                            \
    X(TokenKind::MetaIf, K__DOLLARIF, "$IF")                                                                                                                   \
    X(TokenKind::MetaElseIf, K__DOLLARELSEIF, "$ELSEIF")                                                                                                       \
    X(TokenKind::MetaElse, K__DOLLARELSE, "$ELSE")                                                                                                             \
    X(TokenKind::MetaEndIf, K__DOLLARENDIF, "$ENDIF")                                                                                                          \
    X(TokenKind::MetaInclude, K__DOLLARINCLUDE, "$INCLUDE")                                                                                                    \
    X(TokenKind::MetaIncludeOnce, K__DOLLARINCLUDEONCE, "$INCLUDEONCE")                                                                                        \
    X(TokenKind::MetaStatic, K__DOLLARSTATIC, "$STATIC")                                                                                                       \
    X(TokenKind::MetaDynamic, K__DOLLARDYNAMIC, "$DYNAMIC")                                                                                                    \
    X(TokenKind::MetaFormat, K__DOLLARFORMAT, "$FORMAT")                                                                                                       \
    X(TokenKind::MetaChecking, K__DOLLARCHECKING, "$CHECKING")                                                                                                 \
    X(TokenKind::MetaConsole, K__DOLLARCONSOLE, "$CONSOLE")                                                                                                    \
    X(TokenKind::MetaScreenhide, K__DOLLARSCREENHIDE, "$SCREENHIDE")                                                                                           \
    X(TokenKind::MetaScreenshow, K__DOLLARSCREENSHOW, "$SCREENSHOW")                                                                                           \
    X(TokenKind::MetaResize, K__DOLLARRESIZE, "$RESIZE")                                                                                                       \
    X(TokenKind::MetaLet, K__DOLLARLET, "$LET")                                                                                                                \
    X(TokenKind::MetaError, K__DOLLARERROR, "$ERROR")                                                                                                          \
    X(TokenKind::MetaErrorLocation, K__DOLLARERRORLOCATION, "$ERRORLOCATION")                                                                                  \
    X(TokenKind::MetaColor, K__DOLLARCOLOR, "$COLOR")                                                                                                          \
    X(TokenKind::MetaExeIcon, K__DOLLAREXEICON, "$EXEICON")                                                                                                    \
    X(TokenKind::MetaMidiSoundfont, K__DOLLARMIDISOUNDFONT, "$MIDISOUNDFONT")                                                                                  \
    X(TokenKind::MetaNoPrefix, K__DOLLARNOPREFIX, "$NOPREFIX")                                                                                                 \
    X(TokenKind::MetaDebug, K__DOLLARDEBUG, "$DEBUG")                                                                                                          \
    X(TokenKind::MetaEmbed, K__DOLLAREMBED, "$EMBED")                                                                                                          \
    X(TokenKind::MetaUnstable, K__DOLLARUNSTABLE, "$UNSTABLE")                                                                                                 \
    X(TokenKind::MetaUseLibrary, K__DOLLARUSELIBRARY, "$USELIBRARY")                                                                                           \
    X(TokenKind::MetaVersionInfo, K__DOLLARVERSIONINFO, "$VERSIONINFO")                                                                                        \
    X(TokenKind::MetaPrint, K__DOLLARPRINT, "$PRINT")                                                                                                          \
    X(TokenKind::MetaWarning, K__DOLLARWARNING, "$WARNING")                                                                                                    \
    X(TokenKind::MetaAlign, K__DOLLARALIGN, "$ALIGN")                                                                                                          \
    X(TokenKind::MetaAsserts, K__DOLLARASSERTS, "$ASSERTS")                                                                                                    \
    X(TokenKind::MetaEndIf, K__DOLLAREND, "$END")                                                                                                              \
    X(TokenKind::KwExtBuiltin, K_ABS, "ABS")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ABSOLUTE, "ABSOLUTE")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_ACCESS, "ACCESS")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_APPEND, "APPEND")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_ASC, "ASC")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ATN, "ATN")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_BASE, "BASE")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_BINARY, "BINARY")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_BLOAD, "BLOAD")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_BSAVE, "BSAVE")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_CALLS, "CALLS")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_CDBL, "CDBL")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_CHAIN, "CHAIN")                                                                                                               \
    X(TokenKind::KwChdir, K_CHDIR, "CHDIR")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_CHR_DOLLAR, "CHR$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_CINT, "CINT")                                                                                                                 \
    X(TokenKind::KwCircle, K_CIRCLE, "CIRCLE")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_CLEAR, "CLEAR")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_CLNG, "CLNG")                                                                                                                 \
    X(TokenKind::KwClose, K_CLOSE, "CLOSE")                                                                                                                    \
    X(TokenKind::KwColor, K_COLOR, "COLOR")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_COM, "COM")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_COMMAND_DOLLAR, "COMMAND$")                                                                                                   \
    X(TokenKind::KwCommon, K_COMMON, "COMMON")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_CONSOLE, "CONSOLE")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_COS, "COS")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CSNG, "CSNG")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_CSRLIN, "CSRLIN")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_CUSTOMTYPE, "CUSTOMTYPE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_CVD, "CVD")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CVDMBF, "CVDMBF")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_CVI, "CVI")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CVL, "CVL")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CVS, "CVS")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CVSMBF, "CVSMBF")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_DATE_DOLLAR, "DATE$")                                                                                                         \
    X(TokenKind::KwDef, K_DEF, "DEF")                                                                                                                          \
    X(TokenKind::KwDefDbl, K_DEFDBL, "DEFDBL")                                                                                                                 \
    X(TokenKind::KwDefInt, K_DEFINT, "DEFINT")                                                                                                                 \
    X(TokenKind::KwDefLng, K_DEFLNG, "DEFLNG")                                                                                                                 \
    X(TokenKind::KwDefSng, K_DEFSNG, "DEFSNG")                                                                                                                 \
    X(TokenKind::KwDefStr, K_DEFSTR, "DEFSTR")                                                                                                                 \
    X(TokenKind::KwDraw, K_DRAW, "DRAW")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_DYNAMIC, "DYNAMIC")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_ENDIF, "ENDIF")                                                                                                               \
    X(TokenKind::KwEnviron, K_ENVIRON, "ENVIRON")                                                                                                              \
    X(TokenKind::KwExtBuiltin, K_ENVIRON_DOLLAR, "ENVIRON$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_EOF, "EOF")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ERDEV, "ERDEV")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_ERDEV_DOLLAR, "ERDEV$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_ERL, "ERL")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ERR, "ERR")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_EVERYCASE, "EVERYCASE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_EXP, "EXP")                                                                                                                   \
    X(TokenKind::KwField, K_FIELD, "FIELD")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_FILEATTR, "FILEATTR")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_FILES, "FILES")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_FIX, "FIX")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_FN, "FN")                                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_FRE, "FRE")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_FREE, "FREE")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_FREEFILE, "FREEFILE")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_HEX_DOLLAR, "HEX$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_INKEY_DOLLAR, "INKEY$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_INP, "INP")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_INPUT_DOLLAR, "INPUT$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_INSTR, "INSTR")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_INT, "INT")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_INTERRUPT, "INTERRUPT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_INTERRUPTX, "INTERRUPTX")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_IOCTL, "IOCTL")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_IOCTL_DOLLAR, "IOCTL$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_KEY, "KEY")                                                                                                                   \
    X(TokenKind::KwKill, K_KILL, "KILL")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_LBOUND, "LBOUND")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_LCASE_DOLLAR, "LCASE$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_LEFT_DOLLAR, "LEFT$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_LEN, "LEN")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_LIBRARY, "LIBRARY")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_LIST, "LIST")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_LOC, "LOC")                                                                                                                   \
    X(TokenKind::KwLocate, K_LOCATE, "LOCATE")                                                                                                                 \
    X(TokenKind::KwLock, K_LOCK, "LOCK")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_LOF, "LOF")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_LOG, "LOG")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_LPOS, "LPOS")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_LPRINT, "LPRINT")                                                                                                             \
    X(TokenKind::KwLset, K_LSET, "LSET")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_LTRIM_DOLLAR, "LTRIM$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_MID_DOLLAR, "MID$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_MKD_DOLLAR, "MKD$")                                                                                                           \
    X(TokenKind::KwMkdir, K_MKDIR, "MKDIR")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_MKDMBF_DOLLAR, "MKDMBF$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_MKI_DOLLAR, "MKI$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_MKL_DOLLAR, "MKL$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_MKS_DOLLAR, "MKS$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_MKSMBF_DOLLAR, "MKSMBF$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_NAME, "NAME")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_OCT_DOLLAR, "OCT$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_ONLY, "ONLY")                                                                                                                 \
    X(TokenKind::KwOut, K_OUT, "OUT")                                                                                                                          \
    X(TokenKind::KwExtBuiltin, K_OUTPUT, "OUTPUT")                                                                                                             \
    X(TokenKind::KwPaint, K_PAINT, "PAINT")                                                                                                                    \
    X(TokenKind::KwPalette, K_PALETTE, "PALETTE")                                                                                                              \
    X(TokenKind::KwPcopy, K_PCOPY, "PCOPY")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_PEEK, "PEEK")                                                                                                                 \
    X(TokenKind::KwPen, K_PEN, "PEN")                                                                                                                          \
    X(TokenKind::KwPlay, K_PLAY, "PLAY")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_PMAP, "PMAP")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_POINT, "POINT")                                                                                                               \
    X(TokenKind::KwPoke, K_POKE, "POKE")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_POS, "POS")                                                                                                                   \
    X(TokenKind::KwPreset, K_PRESET, "PRESET")                                                                                                                 \
    X(TokenKind::KwPset, K_PSET, "PSET")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_RANDOM, "RANDOM")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_RESET, "RESET")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_RIGHT_DOLLAR, "RIGHT$")                                                                                                       \
    X(TokenKind::KwRmdir, K_RMDIR, "RMDIR")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_RND, "RND")                                                                                                                   \
    X(TokenKind::KwRset, K_RSET, "RSET")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_RTRIM_DOLLAR, "RTRIM$")                                                                                                       \
    X(TokenKind::KwRun, K_RUN, "RUN")                                                                                                                          \
    X(TokenKind::KwExtBuiltin, K_SADD, "SADD")                                                                                                                 \
    X(TokenKind::KwScreen, K_SCREEN, "SCREEN")                                                                                                                 \
    X(TokenKind::KwSeek, K_SEEK, "SEEK")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_SEG, "SEG")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SETMEM, "SETMEM")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_SGN, "SGN")                                                                                                                   \
    X(TokenKind::KwShell, K_SHELL, "SHELL")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_SIGNAL, "SIGNAL")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_SIN, "SIN")                                                                                                                   \
    X(TokenKind::KwSleep, K_SLEEP, "SLEEP")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K_SMOOTH, "SMOOTH")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_SPACE_DOLLAR, "SPACE$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_SPC, "SPC")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SQR, "SQR")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_STICK, "STICK")                                                                                                               \
    X(TokenKind::KwStop, K_STOP, "STOP")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_STR_DOLLAR, "STR$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_STRETCH, "STRETCH")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_STRIG, "STRIG")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_STRING_DOLLAR, "STRING$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_TAB, "TAB")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_TAN, "TAN")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_TIME_DOLLAR, "TIME$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_TIMER, "TIMER")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_TROFF, "TROFF")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_TRON, "TRON")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_UBOUND, "UBOUND")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_UCASE_DOLLAR, "UCASE$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_UEVENT, "UEVENT")                                                                                                             \
    X(TokenKind::KwUnlock, K_UNLOCK, "UNLOCK")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K_VAL, "VAL")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_VARPTR, "VARPTR")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K_VARPTR_DOLLAR, "VARPTR$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K_VARSEG, "VARSEG")                                                                                                             \
    X(TokenKind::KwView, K_VIEW, "VIEW")                                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_WAIT, "WAIT")                                                                                                                 \
    X(TokenKind::KwWidth, K_WIDTH, "WIDTH")                                                                                                                    \
    X(TokenKind::KwWindow, K_WINDOW, "WINDOW")                                                                                                                 \
    X(TokenKind::KwWrite, K_WRITE, "WRITE")                                                                                                                    \
    X(TokenKind::KwExtBuiltin, K__ACCEPTFILEDROP, "_ACCEPTFILEDROP")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ACOS, "_ACOS")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ACOSH, "_ACOSH")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ADLER32, "_ADLER32")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__ALL, "_ALL")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ALLOWFULLSCREEN, "_ALLOWFULLSCREEN")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__ALPHA, "_ALPHA")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ALPHA32, "_ALPHA32")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__ANTICLOCKWISE, "_ANTICLOCKWISE")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ARCCOT, "_ARCCOT")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ARCCSC, "_ARCCSC")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ARCSEC, "_ARCSEC")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ASIN, "_ASIN")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ASINH, "_ASINH")                                                                                                             \
    X(TokenKind::KwAssert, K__ASSERT, "_ASSERT")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ATAN2, "_ATAN2")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ATANH, "_ATANH")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__AUTO, "_AUTO")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__AUTODISPLAY, "_AUTODISPLAY")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__AXIS, "_AXIS")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__BACKGROUNDCOLOR, "_BACKGROUNDCOLOR")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__BASE64DECODE_DOLLAR, "_BASE64DECODE$")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__BASE64ENCODE_DOLLAR, "_BASE64ENCODE$")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__BEHIND, "_BEHIND")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__BIN_DOLLAR, "_BIN$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__BLEND, "_BLEND")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__BLINK, "_BLINK")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__BLUE, "_BLUE")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__BLUE32, "_BLUE32")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__BRIGHTNESS32, "_BRIGHTNESS32")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__BUTTON, "_BUTTON")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__BUTTONCHANGE, "_BUTTONCHANGE")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CAPSLOCK, "_CAPSLOCK")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__CAST, "_CAST")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CEIL, "_CEIL")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CINP, "_CINP")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CLAMP, "_CLAMP")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CLEAR, "_CLEAR")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CLEARCOLOR, "_CLEARCOLOR")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__CLIP, "_CLIP")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CLIPBOARD_DOLLAR, "_CLIPBOARD$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CLIPBOARDIMAGE, "_CLIPBOARDIMAGE")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__CLOCKWISE, "_CLOCKWISE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__COLORCHOOSERDIALOG, "_COLORCHOOSERDIALOG")                                                                                   \
    X(TokenKind::KwExtBuiltin, K__COMMANDCOUNT, "_COMMANDCOUNT")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__COMPILEDATE_DOLLAR, "_COMPILEDATE$")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__COMPILERVERSION_DOLLAR, "_COMPILERVERSION$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__COMPILETIME_DOLLAR, "_COMPILETIME$")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__CONNECTED, "_CONNECTED")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__CONNECTIONADDRESS, "_CONNECTIONADDRESS")                                                                                     \
    X(TokenKind::KwExtBuiltin, K__CONNECTIONADDRESS_DOLLAR, "_CONNECTIONADDRESS$")                                                                             \
    X(TokenKind::KwExtBuiltin, K__CONSOLE, "_CONSOLE")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__CONSOLECURSOR, "_CONSOLECURSOR")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CONSOLEFONT, "_CONSOLEFONT")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__CONSOLEINPUT, "_CONSOLEINPUT")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CONSOLETITLE, "_CONSOLETITLE")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CONTINUE, "_CONTINUE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__CONTROLCHR, "_CONTROLCHR")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__COPYIMAGE, "_COPYIMAGE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__COPYPALETTE, "_COPYPALETTE")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__COSH, "_COSH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__COT, "_COT")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__COTH, "_COTH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CRC32, "_CRC32")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CSC, "_CSC")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__CSCH, "_CSCH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__CV, "_CV")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__CWD_DOLLAR, "_CWD$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__D2G, "_D2G")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__D2R, "_D2R")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DECODEURL_DOLLAR, "_DECODEURL$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DEFAULTCOLOR, "_DEFAULTCOLOR")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__DEFLATE_DOLLAR, "_DEFLATE$")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DELAY, "_DELAY")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DEPTHBUFFER, "_DEPTHBUFFER")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DESKTOPHEIGHT, "_DESKTOPHEIGHT")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DESKTOPWIDTH, "_DESKTOPWIDTH")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__DEVICE_DOLLAR, "_DEVICE$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__DEVICEINPUT, "_DEVICEINPUT")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DEVICES, "_DEVICES")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__DIR_DOLLAR, "_DIR$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__DISPLAY, "_DISPLAY")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__DISPLAYORDER, "_DISPLAYORDER")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__DONTBLEND, "_DONTBLEND")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__DONTWAIT, "_DONTWAIT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__DROPPEDFILE, "_DROPPEDFILE")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DROPPEDFILE_DOLLAR, "_DROPPEDFILE$")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__EMBEDDED_DOLLAR, "_EMBEDDED$")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ENCODEURL_DOLLAR, "_ENCODEURL$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ENVIRONCOUNT, "_ENVIRONCOUNT")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ERRORLINE, "_ERRORLINE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__ERRORMESSAGE_DOLLAR, "_ERRORMESSAGE$")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__EXIT, "_EXIT")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__EXPLICIT, "_EXPLICIT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__EXPLICITARRAY, "_EXPLICITARRAY")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__FILES_DOLLAR, "_FILES$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__FILLBACKGROUND, "_FILLBACKGROUND")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__FINISHDROP, "_FINISHDROP")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__FONT, "_FONT")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__FONTHEIGHT, "_FONTHEIGHT")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__FONTWIDTH, "_FONTWIDTH")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__FPS, "_FPS")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__FREEFONT, "_FREEFONT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__FREETIMER, "_FREETIMER")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__FULLPATH_DOLLAR, "_FULLPATH$")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__FULLSCREEN, "_FULLSCREEN")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__G2D, "_G2D")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__G2R, "_G2R")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__GREEN, "_GREEN")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__GREEN32, "_GREEN32")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__HARDWARE, "_HARDWARE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__HARDWARE1, "_HARDWARE1")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__HEIGHT, "_HEIGHT")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__HIDE, "_HIDE")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__HSB32, "_HSB32")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__HSBA32, "_HSBA32")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__HUE32, "_HUE32")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__HYPOT, "_HYPOT")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ICON, "_ICON")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__IIF, "_IIF")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__INCLERRORFILE_DOLLAR, "_INCLERRORFILE$")                                                                                     \
    X(TokenKind::KwExtBuiltin, K__INCLERRORLINE, "_INCLERRORLINE")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__INFLATE_DOLLAR, "_INFLATE$")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__INPUTBOX_DOLLAR, "_INPUTBOX$")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__INSTRREV, "_INSTRREV")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__KEEPBACKGROUND, "_KEEPBACKGROUND")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__KEYCLEAR, "_KEYCLEAR")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LASTAXIS, "_LASTAXIS")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LASTBUTTON, "_LASTBUTTON")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__LASTHANDLER, "_LASTHANDLER")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__LASTWHEEL, "_LASTWHEEL")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__LIMIT, "_LIMIT")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__LOADFONT, "_LOADFONT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LOADIMAGE, "_LOADIMAGE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__LOGERROR, "_LOGERROR")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LOGINFO, "_LOGINFO")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__LOGMINLEVEL, "_LOGMINLEVEL")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__LOGTRACE, "_LOGTRACE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LOGWARN, "_LOGWARN")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__LOCAL, "_LOCAL")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MAPTRIANGLE, "_MAPTRIANGLE")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MAPUNICODE, "_MAPUNICODE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MAX, "_MAX")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MD5_DOLLAR, "_MD5$")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MEMCOPY, "_MEMCOPY")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MEMELEMENT, "_MEMELEMENT")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MEMEXISTS, "_MEMEXISTS")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__MEMFILL, "_MEMFILL")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MEMFREE, "_MEMFREE")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MEMGET, "_MEMGET")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MEMIMAGE, "_MEMIMAGE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MEMNEW, "_MEMNEW")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MEMPUT, "_MEMPUT")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MEMSOUND, "_MEMSOUND")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MESSAGEBOX, "_MESSAGEBOX")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MIDDLE, "_MIDDLE")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MIDISOUNDBANK, "_MIDISOUNDBANK")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MIN, "_MIN")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MK_DOLLAR, "_MK$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MOUSEBUTTON, "_MOUSEBUTTON")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MOUSEHIDDEN, "_MOUSEHIDDEN")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MOUSEHIDE, "_MOUSEHIDE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__MOUSEINPUT, "_MOUSEINPUT")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVE, "_MOUSEMOVE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVEMENTX, "_MOUSEMOVEMENTX")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVEMENTY, "_MOUSEMOVEMENTY")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MOUSESHOW, "_MOUSESHOW")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__MOUSEWHEEL, "_MOUSEWHEEL")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MOUSEX, "_MOUSEX")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__MOUSEY, "_MOUSEY")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__NEWHANDLER, "_NEWHANDLER")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__NONE, "_NONE")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__NOTIFYPOPUP, "_NOTIFYPOPUP")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__NUMLOCK, "_NUMLOCK")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__OFF, "_OFF")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ONLY, "_ONLY")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__ONLYBACKGROUND, "_ONLYBACKGROUND")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ONTOP, "_ONTOP")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__OPENCLIENT, "_OPENCLIENT")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__OPENCONNECTION, "_OPENCONNECTION")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__OPENFILEDIALOG_DOLLAR, "_OPENFILEDIALOG$")                                                                                   \
    X(TokenKind::KwExtBuiltin, K__OPENHOST, "_OPENHOST")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__OS_DOLLAR, "_OS$")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__PALETTECOLOR, "_PALETTECOLOR")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__PI, "_PI")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__PIXELSIZE, "_PIXELSIZE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__PRINTIMAGE, "_PRINTIMAGE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__PRINTMODE, "_PRINTMODE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__PRINTSTRING, "_PRINTSTRING")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__PRINTWIDTH, "_PRINTWIDTH")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__R2D, "_R2D")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__R2G, "_R2G")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__READBIT, "_READBIT")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__READFILE_DOLLAR, "_READFILE$")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__RED, "_RED")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__RED32, "_RED32")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__RESETBIT, "_RESETBIT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__RESIZE, "_RESIZE")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__RESIZEHEIGHT, "_RESIZEHEIGHT")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__RESIZEWIDTH, "_RESIZEWIDTH")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__RETAIN, "_RETAIN")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__RGB, "_RGB")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__RGB32, "_RGB32")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__RGBA, "_RGBA")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__RGBA32, "_RGBA32")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ROL, "_ROL")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ROR, "_ROR")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ROUND, "_ROUND")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SATURATION32, "_SATURATION32")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SAVEFILEDIALOG_DOLLAR, "_SAVEFILEDIALOG$")                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SAVEIMAGE, "_SAVEIMAGE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SCALEDHEIGHT, "_SCALEDHEIGHT")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SCALEDWIDTH, "_SCALEDWIDTH")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENCLICK, "_SCREENCLICK")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENEXISTS, "_SCREENEXISTS")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SCREENHIDE, "_SCREENHIDE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SCREENICON, "_SCREENICON")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SCREENIMAGE, "_SCREENIMAGE")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENMOVE, "_SCREENMOVE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SCREENPRINT, "_SCREENPRINT")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENSHOW, "_SCREENSHOW")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SCREENX, "_SCREENX")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SCREENY, "_SCREENY")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SCROLLLOCK, "_SCROLLLOCK")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SEAMLESS, "_SEAMLESS")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SEC, "_SEC")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SECH, "_SECH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SELECTFOLDERDIALOG_DOLLAR, "_SELECTFOLDERDIALOG$")                                                                           \
    X(TokenKind::KwExtBuiltin, K__SETALPHA, "_SETALPHA")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SETBIT, "_SETBIT")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SHELLHIDE, "_SHELLHIDE")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SHL, "_SHL")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SHOW, "_SHOW")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SHR, "_SHR")                                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SINH, "_SINH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SMOOTH, "_SMOOTH")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SMOOTHSHRUNK, "_SMOOTHSHRUNK")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__SMOOTHSTRETCHED, "_SMOOTHSTRETCHED")                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDBAL, "_SNDBAL")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SNDCLOSE, "_SNDCLOSE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDCOPY, "_SNDCOPY")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDGETPOS, "_SNDGETPOS")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SNDLEN, "_SNDLEN")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SNDLIMIT, "_SNDLIMIT")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDLOOP, "_SNDLOOP")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDNEW, "_SNDNEW")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SNDOPEN, "_SNDOPEN")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDOPENRAW, "_SNDOPENRAW")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SNDPAUSE, "_SNDPAUSE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDPAUSED, "_SNDPAUSED")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SNDPLAY, "_SNDPLAY")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYCOPY, "_SNDPLAYCOPY")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYFILE, "_SNDPLAYFILE")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYING, "_SNDPLAYING")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SNDRATE, "_SNDRATE")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDRAW, "_SNDRAW")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SNDRAWBATCH, "_SNDRAWBATCH")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDRAWDONE, "_SNDRAWDONE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SNDRAWLEN, "_SNDRAWLEN")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SNDSETPOS, "_SNDSETPOS")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__SNDSTOP, "_SNDSTOP")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SNDVOL, "_SNDVOL")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__SOFTWARE, "_SOFTWARE")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SQUAREPIXELS, "_SQUAREPIXELS")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__STARTDIR_DOLLAR, "_STARTDIR$")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__STATUSCODE, "_STATUSCODE")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__STRCMP, "_STRCMP")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__STRETCH, "_STRETCH")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__STRICMP, "_STRICMP")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__TANH, "_TANH")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__TITLE_DOLLAR, "_TITLE$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__TOGGLE, "_TOGGLE")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__TOGGLEBIT, "_TOGGLEBIT")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__TOSTR_DOLLAR, "_TOSTR$")                                                                                                     \
    X(TokenKind::KwExtBuiltin, K__TOTALDROPPEDFILES, "_TOTALDROPPEDFILES")                                                                                     \
    X(TokenKind::KwExtBuiltin, K__TRIM_DOLLAR, "_TRIM$")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__UCHARPOS, "_UCHARPOS")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K__UFONTHEIGHT, "_UFONTHEIGHT")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ULINESPACING, "_ULINESPACING")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__UPRINTSTRING, "_UPRINTSTRING")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__UPRINTWIDTH, "_UPRINTWIDTH")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__WAVE, "_WAVE")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K__WHEEL, "_WHEEL")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__WIDTH, "_WIDTH")                                                                                                             \
    X(TokenKind::KwExtBuiltin, K__WINDOWHANDLE, "_WINDOWHANDLE")                                                                                               \
    X(TokenKind::KwExtBuiltin, K__WINDOWHASFOCUS, "_WINDOWHASFOCUS")                                                                                           \
    X(TokenKind::KwExtBuiltin, K__WRITEFILE, "_WRITEFILE")                                                                                                     \
    X(TokenKind::KwExtAligned, K__ALIGNED, "_ALIGNED")                                                                                                         \
    X(TokenKind::KwExtPacked, K__PACKED, "_PACKED")

#define QBC_KEYWORD_EXTRA(X)                                                                                                                                   \
    X(K_B, "B")                                                                                                                                                \
    X(K_BF, "BF")                                                                                                                                              \
    X(K_BIN, "BIN")                                                                                                                                            \
    X(K_BIN_DOLLAR, "BIN$")                                                                                                                                    \
    X(K_CHR, "CHR")                                                                                                                                            \
    X(K_COMMAND, "COMMAND")                                                                                                                                    \
    X(K_COMMANDCOUNT, "COMMANDCOUNT")                                                                                                                          \
    X(K_CURDIR, "CURDIR")                                                                                                                                      \
    X(K_CURDIR_DOLLAR, "CURDIR$")                                                                                                                              \
    X(K_ELEMENTSIZE, "ELEMENTSIZE")                                                                                                                            \
    X(K_FALSE, "FALSE")                                                                                                                                        \
    X(K_FONTHEIGHT, "FONTHEIGHT")                                                                                                                              \
    X(K_FONTWIDTH, "FONTWIDTH")                                                                                                                                \
    X(K_HEIGHT, "HEIGHT")                                                                                                                                      \
    X(K_HEX, "HEX")                                                                                                                                            \
    X(K_INP_DOLLAR, "INP$")                                                                                                                                    \
    X(K_INSTR_DOLLAR, "INSTR$")                                                                                                                                \
    X(K_LCASE, "LCASE")                                                                                                                                        \
    X(K_LEFT, "LEFT")                                                                                                                                          \
    X(K_MID, "MID")                                                                                                                                            \
    X(K_OFFSET, "OFFSET")                                                                                                                                      \
    X(K_PRESERVE, "PRESERVE")                                                                                                                                  \
    X(K_RETAIN, "RETAIN")                                                                                                                                      \
    X(K_RIGHT, "RIGHT")                                                                                                                                        \
    X(K_SCREENHEIGHT, "SCREENHEIGHT")                                                                                                                          \
    X(K_SCREENWIDTH, "SCREENWIDTH")                                                                                                                            \
    X(K_SCREENX, "SCREENX")                                                                                                                                    \
    X(K_SCREENY, "SCREENY")                                                                                                                                    \
    X(K_SIZE, "SIZE")                                                                                                                                          \
    X(K_SPACE, "SPACE")                                                                                                                                        \
    X(K_STR, "STR")                                                                                                                                            \
    X(K_TRIM, "TRIM")                                                                                                                                          \
    X(K_TRIM_DOLLAR, "TRIM$")                                                                                                                                  \
    X(K_TRUE, "TRUE")                                                                                                                                          \
    X(K_UBYTE, "UBYTE")                                                                                                                                        \
    X(K_UCASE, "UCASE")                                                                                                                                        \
    X(K__ERROR_DOLLAR, "_ERROR$")                                                                                                                              \
    X(K__ERRORFILE_DOLLAR, "_ERRORFILE$")                                                                                                                      \
    X(K__FALSE, "_FALSE")                                                                                                                                      \
    X(K__FILES, "_FILES")                                                                                                                                      \
    X(K__MESSAGEBOX_DOLLAR, "_MESSAGEBOX$")                                                                                                                    \
    X(K__OS, "_OS")                                                                                                                                            \
    X(K__READFILE, "_READFILE")                                                                                                                                \
    X(K__SHA1_DOLLAR, "_SHA1$")                                                                                                                                \
    X(K__SHA256_DOLLAR, "_SHA256$")                                                                                                                            \
    X(K__STARTDIR, "_STARTDIR")                                                                                                                                \
    X(K__TRIM, "_TRIM")                                                                                                                                        \
    X(K__TRUE, "_TRUE")

    // Named string constants for keywords, builtins, and extra identifiers.
    namespace Keyword {
        // clang-format off
        #define QBC_KEYWORD_CONST(kind, ident, text) inline constexpr std::string_view ident = text;
        #define QBC_KEYWORD_EXTRA_CONST(ident, text) inline constexpr std::string_view ident = text;
        QBC_KEYWORD_LIST(QBC_KEYWORD_CONST)
        QBC_KEYWORD_EXTRA(QBC_KEYWORD_EXTRA_CONST)
        #undef QBC_KEYWORD_CONST
        #undef QBC_KEYWORD_EXTRA_CONST
        // clang-format on
    } // namespace Keyword

    // Lexer keyword table: string -> TokenKind. Generated from QBC_KEYWORD_LIST.
    inline constexpr std::array<std::pair<std::string_view, TokenKind>, 577> KeywordEntries = {
    // clang-format off
        #define QBC_KEYWORD_ENTRY(kind, ident, text) std::pair<std::string_view, TokenKind>{ text, kind },
        QBC_KEYWORD_LIST(QBC_KEYWORD_ENTRY)
        #undef QBC_KEYWORD_ENTRY
        // clang-format on
    };

    [[nodiscard]] constexpr const char *KeywordName(TokenKind kind) {
        if (kind == TokenKind::KwExtBuiltin) {
            return nullptr;
        }
        for (const auto &[text, k] : KeywordEntries) {
            if (k == kind) {
                return text.data();
            }
        }
        return nullptr;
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
