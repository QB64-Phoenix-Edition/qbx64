// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// Keyword table and canonical-name helpers.
// This header is independent of the Lexer class so parser/semantic/codegen
// stages can use it without pulling in the full lexer.

#include "../runtime/string/qbx_string_util.hpp"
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
    X(TokenKind::KwAlias, K_ALIAS, "ALIAS", "Alias")                                                                                                           \
    X(TokenKind::KwAnd, K_AND, "AND", "And")                                                                                                                   \
    X(TokenKind::KwAny, K_ANY, "ANY", "Any")                                                                                                                   \
    X(TokenKind::KwAs, K_AS, "AS", "As")                                                                                                                       \
    X(TokenKind::KwBeep, K_BEEP, "BEEP", "Beep")                                                                                                               \
    X(TokenKind::KwByRef, K_BYREF, "BYREF", "ByRef")                                                                                                           \
    X(TokenKind::KwByVal, K_BYVAL, "BYVAL", "ByVal")                                                                                                           \
    X(TokenKind::KwCall, K_CALL, "CALL", "Call")                                                                                                               \
    X(TokenKind::KwCase, K_CASE, "CASE", "Case")                                                                                                               \
    X(TokenKind::KwCdecl, K_CDECL, "CDECL", "CDecl")                                                                                                           \
    X(TokenKind::KwConst, K_CONST, "CONST", "Const")                                                                                                           \
    X(TokenKind::KwData, K_DATA, "DATA", "Data")                                                                                                               \
    X(TokenKind::KwDeclare, K_DECLARE, "DECLARE", "Declare")                                                                                                   \
    X(TokenKind::KwDim, K_DIM, "DIM", "Dim")                                                                                                                   \
    X(TokenKind::KwDo, K_DO, "DO", "Do")                                                                                                                       \
    X(TokenKind::KwCls, K_CLS, "CLS", "Cls")                                                                                                                   \
    X(TokenKind::KwElse, K_ELSE, "ELSE", "Else")                                                                                                               \
    X(TokenKind::KwElseIf, K_ELSEIF, "ELSEIF", "ElseIf")                                                                                                       \
    X(TokenKind::KwEnd, K_END, "END", "End")                                                                                                                   \
    X(TokenKind::KwEqv, K_EQV, "EQV", "Eqv")                                                                                                                   \
    X(TokenKind::KwErase, K_ERASE, "ERASE", "Erase")                                                                                                           \
    X(TokenKind::KwError, K_ERROR, "ERROR", "Error")                                                                                                           \
    X(TokenKind::KwExit, K_EXIT, "EXIT", "Exit")                                                                                                               \
    X(TokenKind::KwFor, K_FOR, "FOR", "For")                                                                                                                   \
    X(TokenKind::KwFunction, K_FUNCTION, "FUNCTION", "Function")                                                                                               \
    X(TokenKind::KwGet, K_GET, "GET", "Get")                                                                                                                   \
    X(TokenKind::KwGosub, K_GOSUB, "GOSUB", "GoSub")                                                                                                           \
    X(TokenKind::KwGoto, K_GOTO, "GOTO", "GoTo")                                                                                                               \
    X(TokenKind::KwIf, K_IF, "IF", "If")                                                                                                                       \
    X(TokenKind::KwImp, K_IMP, "IMP", "Imp")                                                                                                                   \
    X(TokenKind::KwInput, K_INPUT, "INPUT", "Input")                                                                                                           \
    X(TokenKind::KwInteger, K_INTEGER, "INTEGER", "Integer")                                                                                                   \
    X(TokenKind::KwIs, K_IS, "IS", "Is")                                                                                                                       \
    X(TokenKind::KwLet, K_LET, "LET", "Let")                                                                                                                   \
    X(TokenKind::KwLine, K_LINE, "LINE", "Line")                                                                                                               \
    X(TokenKind::KwLocal, K_LOCAL, "LOCAL", "Local")                                                                                                           \
    X(TokenKind::KwLong, K_LONG, "LONG", "Long")                                                                                                               \
    X(TokenKind::KwLoop, K_LOOP, "LOOP", "Loop")                                                                                                               \
    X(TokenKind::KwMod, K_MOD, "MOD", "Mod")                                                                                                                   \
    X(TokenKind::KwNext, K_NEXT, "NEXT", "Next")                                                                                                               \
    X(TokenKind::KwNot, K_NOT, "NOT", "Not")                                                                                                                   \
    X(TokenKind::KwOn, K_ON, "ON", "On")                                                                                                                       \
    X(TokenKind::KwOff, K_OFF, "OFF", "Off")                                                                                                                   \
    X(TokenKind::KwOpen, K_OPEN, "OPEN", "Open")                                                                                                               \
    X(TokenKind::KwOption, K_OPTION, "OPTION", "Option")                                                                                                       \
    X(TokenKind::KwOr, K_OR, "OR", "Or")                                                                                                                       \
    X(TokenKind::KwPrint, K_PRINT, "PRINT", "Print")                                                                                                           \
    X(TokenKind::KwPut, K_PUT, "PUT", "Put")                                                                                                                   \
    X(TokenKind::KwRandomize, K_RANDOMIZE, "RANDOMIZE", "Randomize")                                                                                           \
    X(TokenKind::KwRead, K_READ, "READ", "Read")                                                                                                               \
    X(TokenKind::KwRedim, K_REDIM, "REDIM", "ReDim")                                                                                                           \
    X(TokenKind::KwRem, K_REM, "REM", "Rem")                                                                                                                   \
    X(TokenKind::KwRestore, K_RESTORE, "RESTORE", "Restore")                                                                                                   \
    X(TokenKind::KwResume, K_RESUME, "RESUME", "Resume")                                                                                                       \
    X(TokenKind::KwReturn, K_RETURN, "RETURN", "Return")                                                                                                       \
    X(TokenKind::KwSelect, K_SELECT, "SELECT", "Select")                                                                                                       \
    X(TokenKind::KwShared, K_SHARED, "SHARED", "Shared")                                                                                                       \
    X(TokenKind::KwSingle, K_SINGLE, "SINGLE", "Single")                                                                                                       \
    X(TokenKind::KwSound, K_SOUND, "SOUND", "Sound")                                                                                                           \
    X(TokenKind::KwStatic, K_STATIC, "STATIC", "Static")                                                                                                       \
    X(TokenKind::KwStep, K_STEP, "STEP", "Step")                                                                                                               \
    X(TokenKind::KwString, K_STRING, "STRING", "String")                                                                                                       \
    X(TokenKind::KwSub, K_SUB, "SUB", "Sub")                                                                                                                   \
    X(TokenKind::KwSwap, K_SWAP, "SWAP", "Swap")                                                                                                               \
    X(TokenKind::KwSystem, K_SYSTEM, "SYSTEM", "System")                                                                                                       \
    X(TokenKind::KwThen, K_THEN, "THEN", "Then")                                                                                                               \
    X(TokenKind::KwTo, K_TO, "TO", "To")                                                                                                                       \
    X(TokenKind::KwType, K_TYPE, "TYPE", "Type")                                                                                                               \
    X(TokenKind::KwUntil, K_UNTIL, "UNTIL", "Until")                                                                                                           \
    X(TokenKind::KwUsing, K_USING, "USING", "Using")                                                                                                           \
    X(TokenKind::KwWend, K_WEND, "WEND", "Wend")                                                                                                               \
    X(TokenKind::KwWhile, K_WHILE, "WHILE", "While")                                                                                                           \
    X(TokenKind::KwXor, K_XOR, "XOR", "Xor")                                                                                                                   \
    X(TokenKind::KwDouble, K_DOUBLE, "DOUBLE", "Double")                                                                                                       \
    X(TokenKind::KwExtAndAlso, K__ANDALSO, "_ANDALSO", "_AndAlso")                                                                                             \
    X(TokenKind::KwExtOrElse, K__ORELSE, "_ORELSE", "_OrElse")                                                                                                 \
    X(TokenKind::KwExtNegate, K__NEGATE, "_NEGATE", "_Negate")                                                                                                 \
    X(TokenKind::KwExtByte, K__BYTE, "_BYTE", "_Byte")                                                                                                         \
    X(TokenKind::KwExtUnsigned, K__UNSIGNED, "_UNSIGNED", "_Unsigned")                                                                                         \
    X(TokenKind::KwExtOffset, K__OFFSET, "_OFFSET", "_Offset")                                                                                                 \
    X(TokenKind::KwExtFloat, K__FLOAT, "_FLOAT", "_Float")                                                                                                     \
    X(TokenKind::KwExtDefine, K__DEFINE, "_DEFINE", "_Define")                                                                                                 \
    X(TokenKind::KwExtBit, K__BIT, "_BIT", "_Bit")                                                                                                             \
    X(TokenKind::KwExtInteger64, K__INTEGER64, "_INTEGER64", "_Integer64")                                                                                     \
    X(TokenKind::KwExtMem, K__MEM, "_MEM", "_Mem")                                                                                                             \
    X(TokenKind::KwExtNewImage, K__NEWIMAGE, "_NEWIMAGE", "_NewImage")                                                                                         \
    X(TokenKind::KwExtPutImage, K__PUTIMAGE, "_PUTIMAGE", "_PutImage")                                                                                         \
    X(TokenKind::KwExtSource, K__SOURCE, "_SOURCE", "_Source")                                                                                                 \
    X(TokenKind::KwExtDest, K__DEST, "_DEST", "_Dest")                                                                                                         \
    X(TokenKind::KwExtFreeImage, K__FREEIMAGE, "_FREEIMAGE", "_FreeImage")                                                                                     \
    X(TokenKind::KwPreserve, K_PRESERVE, "PRESERVE", "Preserve")                                                                                               \
    X(TokenKind::KwExtPreserve, K__PRESERVE, "_PRESERVE", "_Preserve")                                                                                         \
    X(TokenKind::KwExtTitle, K__TITLE, "_TITLE", "_Title")                                                                                                     \
    X(TokenKind::KwExtFileExists, K__FILEEXISTS, "_FILEEXISTS", "_FileExists")                                                                                 \
    X(TokenKind::KwExtDirExists, K__DIREXISTS, "_DIREXISTS", "_DirExists")                                                                                     \
    X(TokenKind::KwExtKeyDown, K__KEYDOWN, "_KEYDOWN", "_KeyDown")                                                                                             \
    X(TokenKind::KwExtEcho, K__ECHO, "_ECHO", "_Echo")                                                                                                         \
    X(TokenKind::KwExtKeyhit, K__KEYHIT, "_KEYHIT", "_KeyHit")                                                                                                 \
    X(TokenKind::MetaIf, K__DOLLARIF, "$IF", "$If")                                                                                                            \
    X(TokenKind::MetaElseIf, K__DOLLARELSEIF, "$ELSEIF", "$ElseIf")                                                                                            \
    X(TokenKind::MetaElse, K__DOLLARELSE, "$ELSE", "$Else")                                                                                                    \
    X(TokenKind::MetaEndIf, K__DOLLARENDIF, "$ENDIF", "$EndIf")                                                                                                \
    X(TokenKind::MetaInclude, K__DOLLARINCLUDE, "$INCLUDE", "$Include")                                                                                        \
    X(TokenKind::MetaIncludeOnce, K__DOLLARINCLUDEONCE, "$INCLUDEONCE", "$IncludeOnce")                                                                        \
    X(TokenKind::MetaStatic, K__DOLLARSTATIC, "$STATIC", "$Static")                                                                                            \
    X(TokenKind::MetaDynamic, K__DOLLARDYNAMIC, "$DYNAMIC", "$Dynamic")                                                                                        \
    X(TokenKind::MetaFormat, K__DOLLARFORMAT, "$FORMAT", "$Format")                                                                                            \
    X(TokenKind::MetaChecking, K__DOLLARCHECKING, "$CHECKING", "$Checking")                                                                                    \
    X(TokenKind::MetaConsole, K__DOLLARCONSOLE, "$CONSOLE", "$Console")                                                                                        \
    X(TokenKind::MetaScreenhide, K__DOLLARSCREENHIDE, "$SCREENHIDE", "$ScreenHide")                                                                            \
    X(TokenKind::MetaScreenshow, K__DOLLARSCREENSHOW, "$SCREENSHOW", "$ScreenShow")                                                                            \
    X(TokenKind::MetaResize, K__DOLLARRESIZE, "$RESIZE", "$Resize")                                                                                            \
    X(TokenKind::MetaLet, K__DOLLARLET, "$LET", "$Let")                                                                                                        \
    X(TokenKind::MetaError, K__DOLLARERROR, "$ERROR", "$Error")                                                                                                \
    X(TokenKind::MetaErrorLocation, K__DOLLARERRORLOCATION, "$ERRORLOCATION", "$ErrorLocation")                                                                \
    X(TokenKind::MetaColor, K__DOLLARCOLOR, "$COLOR", "$Color")                                                                                                \
    X(TokenKind::MetaExeIcon, K__DOLLAREXEICON, "$EXEICON", "$ExeIcon")                                                                                        \
    X(TokenKind::MetaMidiSoundfont, K__DOLLARMIDISOUNDFONT, "$MIDISOUNDFONT", "$MidiSoundfont")                                                                \
    X(TokenKind::MetaNoPrefix, K__DOLLARNOPREFIX, "$NOPREFIX", "$NoPrefix")                                                                                    \
    X(TokenKind::MetaDebug, K__DOLLARDEBUG, "$DEBUG", "$Debug")                                                                                                \
    X(TokenKind::MetaEmbed, K__DOLLAREMBED, "$EMBED", "$Embed")                                                                                                \
    X(TokenKind::MetaUnstable, K__DOLLARUNSTABLE, "$UNSTABLE", "$Unstable")                                                                                    \
    X(TokenKind::MetaUseLibrary, K__DOLLARUSELIBRARY, "$USELIBRARY", "$UseLibrary")                                                                            \
    X(TokenKind::MetaVersionInfo, K__DOLLARVERSIONINFO, "$VERSIONINFO", "$VersionInfo")                                                                        \
    X(TokenKind::MetaPrint, K__DOLLARPRINT, "$PRINT", "$Print")                                                                                                \
    X(TokenKind::MetaWarning, K__DOLLARWARNING, "$WARNING", "$Warning")                                                                                        \
    X(TokenKind::MetaAlign, K__DOLLARALIGN, "$ALIGN", "$Align")                                                                                                \
    X(TokenKind::MetaAsserts, K__DOLLARASSERTS, "$ASSERTS", "$Asserts")                                                                                        \
    X(TokenKind::MetaEndIf, K__DOLLAREND, "$END", "$End")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_ABS, "ABS", "Abs")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_ABSOLUTE, "ABSOLUTE", "Absolute")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_ACCESS, "ACCESS", "Access")                                                                                                   \
    X(TokenKind::KwAppend, K_APPEND, "APPEND", "Append")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_ASC, "ASC", "Asc")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_ATN, "ATN", "Atn")                                                                                                            \
    X(TokenKind::KwBase, K_BASE, "BASE", "Base")                                                                                                               \
    X(TokenKind::KwBinary, K_BINARY, "BINARY", "Binary")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_BLOAD, "BLOAD", "BLoad")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_BSAVE, "BSAVE", "BSave")                                                                                                      \
    X(TokenKind::KwCalls, K_CALLS, "CALLS", "Calls")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_CDBL, "CDBL", "CDbl")                                                                                                         \
    X(TokenKind::KwChain, K_CHAIN, "CHAIN", "Chain")                                                                                                           \
    X(TokenKind::KwChdir, K_CHDIR, "CHDIR", "ChDir")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_CHR_DOLLAR, "CHR$", "Chr$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CINT, "CINT", "CInt")                                                                                                         \
    X(TokenKind::KwCircle, K_CIRCLE, "CIRCLE", "Circle")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_CLEAR, "CLEAR", "Clear")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_CLNG, "CLNG", "CLng")                                                                                                         \
    X(TokenKind::KwClose, K_CLOSE, "CLOSE", "Close")                                                                                                           \
    X(TokenKind::KwColor, K_COLOR, "COLOR", "Color")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_COM, "COM", "Com")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_COMMAND_DOLLAR, "COMMAND$", "Command$")                                                                                       \
    X(TokenKind::KwCommon, K_COMMON, "COMMON", "Common")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_CONSOLE, "CONSOLE", "Console")                                                                                                \
    X(TokenKind::KwExtBuiltin, K_COS, "COS", "Cos")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_CSNG, "CSNG", "CSng")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_CSRLIN, "CSRLIN", "CsrLin")                                                                                                   \
    X(TokenKind::KwCustomType, K_CUSTOMTYPE, "CUSTOMTYPE", "CustomType")                                                                                       \
    X(TokenKind::KwExtBuiltin, K_CVD, "CVD", "CVD")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_CVDMBF, "CVDMBF", "CVDMBF")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_CVI, "CVI", "CVI")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_CVL, "CVL", "CVL")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_CVS, "CVS", "CVS")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_CVSMBF, "CVSMBF", "CVSMBF")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_DATE_DOLLAR, "DATE$", "Date$")                                                                                                \
    X(TokenKind::KwDef, K_DEF, "DEF", "Def")                                                                                                                   \
    X(TokenKind::KwDefDbl, K_DEFDBL, "DEFDBL", "DefDbl")                                                                                                       \
    X(TokenKind::KwDefInt, K_DEFINT, "DEFINT", "DefInt")                                                                                                       \
    X(TokenKind::KwDefLng, K_DEFLNG, "DEFLNG", "DefLng")                                                                                                       \
    X(TokenKind::KwDefSng, K_DEFSNG, "DEFSNG", "DefSng")                                                                                                       \
    X(TokenKind::KwDefStr, K_DEFSTR, "DEFSTR", "DefStr")                                                                                                       \
    X(TokenKind::KwDraw, K_DRAW, "DRAW", "Draw")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_ENDIF, "ENDIF", "EndIf")                                                                                                      \
    X(TokenKind::KwEnviron, K_ENVIRON, "ENVIRON", "Environ")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ENVIRON_DOLLAR, "ENVIRON$", "Environ$")                                                                                       \
    X(TokenKind::KwExtBuiltin, K_EOF, "EOF", "EOF")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_ERDEV, "ERDEV", "ErDev")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_ERDEV_DOLLAR, "ERDEV$", "ErDev$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_ERL, "ERL", "Erl")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_ERR, "ERR", "Err")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_EVERYCASE, "EVERYCASE", "EveryCase")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_EXP, "EXP", "Exp")                                                                                                            \
    X(TokenKind::KwField, K_FIELD, "FIELD", "Field")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_FILEATTR, "FILEATTR", "FileAttr")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_FILES, "FILES", "Files")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_FIX, "FIX", "Fix")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_FN, "FN", "Fn")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_FRE, "FRE", "Fre")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_FREE, "FREE", "Free")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_FREEFILE, "FREEFILE", "FreeFile")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_HEX_DOLLAR, "HEX$", "Hex$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_INKEY_DOLLAR, "INKEY$", "InKey$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_INP, "INP", "Inp")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_INPUT_DOLLAR, "INPUT$", "Input$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_INSTR, "INSTR", "InStr")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_INT, "INT", "Int")                                                                                                            \
    X(TokenKind::KwIoctl, K_IOCTL, "IOCTL", "IoCtl")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_IOCTL_DOLLAR, "IOCTL$", "IoCtl$")                                                                                             \
    X(TokenKind::KwKey, K_KEY, "KEY", "Key")                                                                                                                   \
    X(TokenKind::KwKill, K_KILL, "KILL", "Kill")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_LBOUND, "LBOUND", "LBound")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_LCASE_DOLLAR, "LCASE$", "LCase$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_LEFT_DOLLAR, "LEFT$", "Left$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K_LEN, "LEN", "Len")                                                                                                            \
    X(TokenKind::KwLibrary, K_LIBRARY, "LIBRARY", "Library")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_LIST, "LIST", "List")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_LOC, "LOC", "Loc")                                                                                                            \
    X(TokenKind::KwLocate, K_LOCATE, "LOCATE", "Locate")                                                                                                       \
    X(TokenKind::KwLock, K_LOCK, "LOCK", "Lock")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_LOF, "LOF", "LOF")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_LOG, "LOG", "Log")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_LPOS, "LPOS", "LPos")                                                                                                         \
    X(TokenKind::KwLprint, K_LPRINT, "LPRINT", "LPrint")                                                                                                       \
    X(TokenKind::KwLset, K_LSET, "LSET", "LSet")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_LTRIM_DOLLAR, "LTRIM$", "LTrim$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_MID_DOLLAR, "MID$", "Mid$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_MKD_DOLLAR, "MKD$", "MKD$")                                                                                                   \
    X(TokenKind::KwMkdir, K_MKDIR, "MKDIR", "MkDir")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_MKDMBF_DOLLAR, "MKDMBF$", "MKDMBF$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_MKI_DOLLAR, "MKI$", "MKI$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_MKL_DOLLAR, "MKL$", "MKL$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_MKS_DOLLAR, "MKS$", "MKS$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_MKSMBF_DOLLAR, "MKSMBF$", "MKSMBF$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_NAME, "NAME", "Name")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_OCT_DOLLAR, "OCT$", "Oct$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_ONLY, "ONLY", "Only")                                                                                                         \
    X(TokenKind::KwOut, K_OUT, "OUT", "Out")                                                                                                                   \
    X(TokenKind::KwOutput, K_OUTPUT, "OUTPUT", "Output")                                                                                                       \
    X(TokenKind::KwPaint, K_PAINT, "PAINT", "Paint")                                                                                                           \
    X(TokenKind::KwPalette, K_PALETTE, "PALETTE", "Palette")                                                                                                   \
    X(TokenKind::KwPcopy, K_PCOPY, "PCOPY", "PCopy")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_PEEK, "PEEK", "Peek")                                                                                                         \
    X(TokenKind::KwPen, K_PEN, "PEN", "Pen")                                                                                                                   \
    X(TokenKind::KwPlay, K_PLAY, "PLAY", "Play")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_PMAP, "PMAP", "PMap")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_POINT, "POINT", "Point")                                                                                                      \
    X(TokenKind::KwPoke, K_POKE, "POKE", "Poke")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_POS, "POS", "Pos")                                                                                                            \
    X(TokenKind::KwPreset, K_PRESET, "PRESET", "Preset")                                                                                                       \
    X(TokenKind::KwPset, K_PSET, "PSET", "PSet")                                                                                                               \
    X(TokenKind::KwRandom, K_RANDOM, "RANDOM", "Random")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_RESET, "RESET", "Reset")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_RIGHT_DOLLAR, "RIGHT$", "Right$")                                                                                             \
    X(TokenKind::KwRmdir, K_RMDIR, "RMDIR", "RmDir")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_RND, "RND", "Rnd")                                                                                                            \
    X(TokenKind::KwRset, K_RSET, "RSET", "RSet")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_RTRIM_DOLLAR, "RTRIM$", "RTrim$")                                                                                             \
    X(TokenKind::KwRun, K_RUN, "RUN", "Run")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SADD, "SADD", "SAdd")                                                                                                         \
    X(TokenKind::KwScreen, K_SCREEN, "SCREEN", "Screen")                                                                                                       \
    X(TokenKind::KwSeek, K_SEEK, "SEEK", "Seek")                                                                                                               \
    X(TokenKind::KwSeg, K_SEG, "SEG", "Seg")                                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SETMEM, "SETMEM", "SetMem")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SETUEVENT, "SETUEVENT", "SetUEvent")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_SGN, "SGN", "Sgn")                                                                                                            \
    X(TokenKind::KwShell, K_SHELL, "SHELL", "Shell")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_SIGNAL, "SIGNAL", "Signal")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SIN, "SIN", "Sin")                                                                                                            \
    X(TokenKind::KwSleep, K_SLEEP, "SLEEP", "Sleep")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K_SMOOTH, "SMOOTH", "Smooth")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_SPACE_DOLLAR, "SPACE$", "Space$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_SPC, "SPC", "Spc")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_SQR, "SQR", "Sqr")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_STICK, "STICK", "Stick")                                                                                                      \
    X(TokenKind::KwStop, K_STOP, "STOP", "Stop")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_STR_DOLLAR, "STR$", "Str$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_STRETCH, "STRETCH", "Stretch")                                                                                                \
    X(TokenKind::KwExtBuiltin, K_STRIG, "STRIG", "Strig")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_STRING_DOLLAR, "STRING$", "String$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_TAB, "TAB", "Tab")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_TAN, "TAN", "Tan")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_TIME_DOLLAR, "TIME$", "Time$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K_TIMER, "TIMER", "Timer")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_TROFF, "TROFF", "Troff")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K_TRON, "TRON", "Tron")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K_UBOUND, "UBOUND", "UBound")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_UCASE_DOLLAR, "UCASE$", "UCase$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K_UEVENT, "UEVENT", "UEvent")                                                                                                   \
    X(TokenKind::KwUnlock, K_UNLOCK, "UNLOCK", "Unlock")                                                                                                       \
    X(TokenKind::KwExtBuiltin, K_VAL, "VAL", "Val")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K_VARPTR, "VARPTR", "VarPtr")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K_VARPTR_DOLLAR, "VARPTR$", "VarPtr$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K_VARSEG, "VARSEG", "VarSeg")                                                                                                   \
    X(TokenKind::KwView, K_VIEW, "VIEW", "View")                                                                                                               \
    X(TokenKind::KwExtBuiltin, K_WAIT, "WAIT", "Wait")                                                                                                         \
    X(TokenKind::KwWidth, K_WIDTH, "WIDTH", "Width")                                                                                                           \
    X(TokenKind::KwWindow, K_WINDOW, "WINDOW", "Window")                                                                                                       \
    X(TokenKind::KwWrite, K_WRITE, "WRITE", "Write")                                                                                                           \
    X(TokenKind::KwExtBuiltin, K__ACCEPTFILEDROP, "_ACCEPTFILEDROP", "_AcceptFileDrop")                                                                        \
    X(TokenKind::KwExtBuiltin, K__ACOS, "_ACOS", "_ACos")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__ACOSH, "_ACOSH", "_ACosH")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__ADLER32, "_ADLER32", "_Adler32")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ALL, "_ALL", "_All")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__ALLOWFULLSCREEN, "_ALLOWFULLSCREEN", "_AllowFullScreen")                                                                     \
    X(TokenKind::KwExtBuiltin, K__ALPHA, "_ALPHA", "_Alpha")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__ALPHA32, "_ALPHA32", "_Alpha32")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__ANTICLOCKWISE, "_ANTICLOCKWISE", "_AntiClockwise")                                                                           \
    X(TokenKind::KwExtBuiltin, K__ARCCOT, "_ARCCOT", "_ArcCot")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__ARCCSC, "_ARCCSC", "_ArcCsc")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__ARCSEC, "_ARCSEC", "_ArcSec")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__ASIN, "_ASIN", "_ASin")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__ASINH, "_ASINH", "_ASinH")                                                                                                   \
    X(TokenKind::KwAssert, K__ASSERT, "_ASSERT", "_Assert")                                                                                                    \
    X(TokenKind::KwExtBuiltin, K__ATAN2, "_ATAN2", "_ATan2")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__ATANH, "_ATANH", "_ATanH")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__AUTO, "_AUTO", "_Auto")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__AUTODISPLAY, "_AUTODISPLAY", "_AutoDisplay")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__AXIS, "_AXIS", "_Axis")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__BACKGROUNDCOLOR, "_BACKGROUNDCOLOR", "_BackgroundColor")                                                                     \
    X(TokenKind::KwExtBuiltin, K__BASE64DECODE_DOLLAR, "_BASE64DECODE$", "_Base64Decode$")                                                                     \
    X(TokenKind::KwExtBuiltin, K__BASE64ENCODE_DOLLAR, "_BASE64ENCODE$", "_Base64Encode$")                                                                     \
    X(TokenKind::KwExtBuiltin, K__BEHIND, "_BEHIND", "_Behind")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__BIN_DOLLAR, "_BIN$", "_Bin$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__BLEND, "_BLEND", "_Blend")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__BLINK, "_BLINK", "_Blink")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__BLUE, "_BLUE", "_Blue")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__BLUE32, "_BLUE32", "_Blue32")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__BRIGHTNESS32, "_BRIGHTNESS32", "_Brightness32")                                                                              \
    X(TokenKind::KwExtBuiltin, K__BUTTON, "_BUTTON", "_Button")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__BUTTONCHANGE, "_BUTTONCHANGE", "_ButtonChange")                                                                              \
    X(TokenKind::KwExtBuiltin, K__CAPSLOCK, "_CAPSLOCK", "_CapsLock")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__CAST, "_CAST", "_Cast")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__CEIL, "_CEIL", "_Ceil")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__CINP, "_CINP", "_CInp")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__CLAMP, "_CLAMP", "_Clamp")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__CLEAR, "_CLEAR", "_Clear")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__CLEARCOLOR, "_CLEARCOLOR", "_ClearColor")                                                                                    \
    X(TokenKind::KwClip, K__CLIP, "_CLIP", "_Clip")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K__CLIPBOARD_DOLLAR, "_CLIPBOARD$", "_Clipboard$")                                                                              \
    X(TokenKind::KwExtBuiltin, K__CLIPBOARDIMAGE, "_CLIPBOARDIMAGE", "_ClipboardImage")                                                                        \
    X(TokenKind::KwExtBuiltin, K__CLOCKWISE, "_CLOCKWISE", "_Clockwise")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__COLORCHOOSERDIALOG, "_COLORCHOOSERDIALOG", "_ColorChooserDialog")                                                            \
    X(TokenKind::KwExtBuiltin, K__COMMANDCOUNT, "_COMMANDCOUNT", "_CommandCount")                                                                              \
    X(TokenKind::KwExtBuiltin, K__COMPILEDATE_DOLLAR, "_COMPILEDATE$", "_CompileDate$")                                                                        \
    X(TokenKind::KwExtBuiltin, K__COMPILERVERSION_DOLLAR, "_COMPILERVERSION$", "_CompilerVersion$")                                                            \
    X(TokenKind::KwExtBuiltin, K__COMPILETIME_DOLLAR, "_COMPILETIME$", "_CompileTime$")                                                                        \
    X(TokenKind::KwExtBuiltin, K__CONNECTED, "_CONNECTED", "_Connected")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__CONNECTIONADDRESS, "_CONNECTIONADDRESS", "_ConnectionAddress")                                                               \
    X(TokenKind::KwExtBuiltin, K__CONNECTIONADDRESS_DOLLAR, "_CONNECTIONADDRESS$", "_ConnectionAddress$")                                                      \
    X(TokenKind::KwExtBuiltin, K__CONSOLE, "_CONSOLE", "_Console")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__CONSOLECURSOR, "_CONSOLECURSOR", "_ConsoleCursor")                                                                           \
    X(TokenKind::KwExtBuiltin, K__CONSOLEFONT, "_CONSOLEFONT", "_ConsoleFont")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__CONSOLEINPUT, "_CONSOLEINPUT", "_ConsoleInput")                                                                              \
    X(TokenKind::KwExtBuiltin, K__CONSOLETITLE, "_CONSOLETITLE", "_ConsoleTitle")                                                                              \
    X(TokenKind::KwExtBuiltin, K__CONTINUE, "_CONTINUE", "_Continue")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__CONTROLCHR, "_CONTROLCHR", "_ControlChr")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__COPYIMAGE, "_COPYIMAGE", "_CopyImage")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__COPYPALETTE, "_COPYPALETTE", "_CopyPalette")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__COSH, "_COSH", "_CosH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__COT, "_COT", "_Cot")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__COTH, "_COTH", "_CotH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__CRC32, "_CRC32", "_CRC32")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__CSC, "_CSC", "_Csc")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__CSCH, "_CSCH", "_CscH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__CV, "_CV", "_CV")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K__CWD_DOLLAR, "_CWD$", "_CWD$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__D2G, "_D2G", "_D2G")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__D2R, "_D2R", "_D2R")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__DECODEURL_DOLLAR, "_DECODEURL$", "_DecodeURL$")                                                                              \
    X(TokenKind::KwExtBuiltin, K__DEFAULTCOLOR, "_DEFAULTCOLOR", "_DefaultColor")                                                                              \
    X(TokenKind::KwExtBuiltin, K__DEFLATE_DOLLAR, "_DEFLATE$", "_Deflate$")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__DELAY, "_DELAY", "_Delay")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__DEPTHBUFFER, "_DEPTHBUFFER", "_DepthBuffer")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DESKTOPHEIGHT, "_DESKTOPHEIGHT", "_DesktopHeight")                                                                           \
    X(TokenKind::KwExtBuiltin, K__DESKTOPREFRESHRATE, "_DESKTOPREFRESHRATE", "_DesktopRefreshRate")                                                            \
    X(TokenKind::KwExtBuiltin, K__DESKTOPWIDTH, "_DESKTOPWIDTH", "_DesktopWidth")                                                                              \
    X(TokenKind::KwExtBuiltin, K__DEVICE_DOLLAR, "_DEVICE$", "_Device$")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__DEVICEINPUT, "_DEVICEINPUT", "_DeviceInput")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__DEVICES, "_DEVICES", "_Devices")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DIR_DOLLAR, "_DIR$", "_Dir$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__DISABLE, "_DISABLE", "_Disable")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DISPLAY, "_DISPLAY", "_Display")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__DISPLAYORDER, "_DISPLAYORDER", "_DisplayOrder")                                                                              \
    X(TokenKind::KwExtBuiltin, K__DONTBLEND, "_DONTBLEND", "_DontBlend")                                                                                       \
    X(TokenKind::KwDontWait, K__DONTWAIT, "_DONTWAIT", "_DontWait")                                                                                            \
    X(TokenKind::KwExtBuiltin, K__DROPPEDFILE_DOLLAR, "_DROPPEDFILE$", "_DroppedFile$")                                                                        \
    X(TokenKind::KwExtBuiltin, K__EMBEDDED_DOLLAR, "_EMBEDDED$", "_Embedded$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ENCODEURL_DOLLAR, "_ENCODEURL$", "_EncodeURL$")                                                                              \
    X(TokenKind::KwExtBuiltin, K__ENVIRONCOUNT, "_ENVIRONCOUNT", "_EnvironCount")                                                                              \
    X(TokenKind::KwExtBuiltin, K__ERRORFILE_DOLLAR, "_ERRORFILE$", "_ErrorFile$")                                                                              \
    X(TokenKind::KwExtBuiltin, K__ERRORLINE, "_ERRORLINE", "_ErrorLine")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__ERRORMESSAGE_DOLLAR, "_ERRORMESSAGE$", "_ErrorMessage$")                                                                     \
    X(TokenKind::KwExtBuiltin, K__EXIT, "_EXIT", "_Exit")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__EXPLICIT, "_EXPLICIT", "_Explicit")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__EXPLICITARRAY, "_EXPLICITARRAY", "_ExplicitArray")                                                                           \
    X(TokenKind::KwExtBuiltin, K__FILES_DOLLAR, "_FILES$", "_Files$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__FILLBACKGROUND, "_FILLBACKGROUND", "_FillBackground")                                                                        \
    X(TokenKind::KwExtBuiltin, K__FINISHDROP, "_FINISHDROP", "_FinishDrop")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__FONT, "_FONT", "_Font")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__FONTHEIGHT, "_FONTHEIGHT", "_FontHeight")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__FONTWIDTH, "_FONTWIDTH", "_FontWidth")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__FPS, "_FPS", "_FPS")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__FREEFONT, "_FREEFONT", "_FreeFont")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__FREETIMER, "_FREETIMER", "_FreeTimer")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__FULLPATH_DOLLAR, "_FULLPATH$", "_FullPath$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__FULLSCREEN, "_FULLSCREEN", "_FullScreen")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__G2D, "_G2D", "_G2D")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__G2R, "_G2R", "_G2R")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__GLRENDER, "_GLRENDER", "_GLRender")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__GREEN, "_GREEN", "_Green")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__GREEN32, "_GREEN32", "_Green32")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__HARDWARE, "_HARDWARE", "_Hardware")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__HARDWARE1, "_HARDWARE1", "_Hardware1")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__HEIGHT, "_HEIGHT", "_Height")                                                                                                \
    X(TokenKind::KwHide, K__HIDE, "_HIDE", "_Hide")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K__HSB32, "_HSB32", "_HSB32")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__HSBA32, "_HSBA32", "_HSBA32")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__HUE32, "_HUE32", "_Hue32")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__HYPOT, "_HYPOT", "_Hypot")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__ICON, "_ICON", "_Icon")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__IIF, "_IIF", "_IIF")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__INCLERRORFILE_DOLLAR, "_INCLERRORFILE$", "_InclErrorFile$")                                                                  \
    X(TokenKind::KwExtBuiltin, K__INCLERRORLINE, "_INCLERRORLINE", "_InclErrorLine")                                                                           \
    X(TokenKind::KwExtBuiltin, K__INFLATE_DOLLAR, "_INFLATE$", "_Inflate$")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__INPUTBOX_DOLLAR, "_INPUTBOX$", "_InputBox$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__INSTRREV, "_INSTRREV", "_InStrRev")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__KEEPBACKGROUND, "_KEEPBACKGROUND", "_KeepBackground")                                                                        \
    X(TokenKind::KwExtBuiltin, K__KEYCLEAR, "_KEYCLEAR", "_KeyClear")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__LASTAXIS, "_LASTAXIS", "_LastAxis")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__LASTBUTTON, "_LASTBUTTON", "_LastButton")                                                                                    \
    X(TokenKind::KwLastHandler, K__LASTHANDLER, "_LASTHANDLER", "_LastHandler")                                                                                \
    X(TokenKind::KwExtBuiltin, K__LASTWHEEL, "_LASTWHEEL", "_LastWheel")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LIMIT, "_LIMIT", "_Limit")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__LOADFONT, "_LOADFONT", "_LoadFont")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__LOADIMAGE, "_LOADIMAGE", "_LoadImage")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__LOGERROR, "_LOGERROR", "_LogError")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__LOGINFO, "_LOGINFO", "_LogInfo")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__LOGMINLEVEL, "_LOGMINLEVEL", "_LogMinLevel")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__LOGTRACE, "_LOGTRACE", "_LogTrace")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__LOGWARN, "_LOGWARN", "_LogWarn")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MAPTRIANGLE, "_MAPTRIANGLE", "_MapTriangle")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MAPUNICODE, "_MAPUNICODE", "_MapUnicode")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__MAX, "_MAX", "_Max")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MD5_DOLLAR, "_MD5$", "_MD5$")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MEMCOPY, "_MEMCOPY", "_MemCopy")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MEMELEMENT, "_MEMELEMENT", "_MemElement")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__MEMEXISTS, "_MEMEXISTS", "_MemExists")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MEMFILL, "_MEMFILL", "_MemFill")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MEMFREE, "_MEMFREE", "_MemFree")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__MEMGET, "_MEMGET", "_MemGet")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MEMIMAGE, "_MEMIMAGE", "_MemImage")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__MEMNEW, "_MEMNEW", "_MemNew")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MEMPUT, "_MEMPUT", "_MemPut")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MEMSOUND, "_MEMSOUND", "_MemSound")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__MESSAGEBOX, "_MESSAGEBOX", "_MessageBox")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__MIDDLE, "_MIDDLE", "_Middle")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MIDISOUNDBANK, "_MIDISOUNDBANK", "_MIDISoundBank")                                                                           \
    X(TokenKind::KwExtBuiltin, K__MIN, "_MIN", "_Min")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__MK_DOLLAR, "_MK$", "_MK$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__MOUSEBUTTON, "_MOUSEBUTTON", "_MouseButton")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MOUSECURSOR, "_MOUSECURSOR", "_MouseCursor")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MOUSEDISABLED, "_MOUSEDISABLED", "_MouseDisabled")                                                                           \
    X(TokenKind::KwExtBuiltin, K__MOUSEHIDDEN, "_MOUSEHIDDEN", "_MouseHidden")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__MOUSEHIDE, "_MOUSEHIDE", "_MouseHide")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MOUSEINPUT, "_MOUSEINPUT", "_MouseInput")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVE, "_MOUSEMOVE", "_MouseMove")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVEMENTX, "_MOUSEMOVEMENTX", "_MouseMovementX")                                                                        \
    X(TokenKind::KwExtBuiltin, K__MOUSEMOVEMENTY, "_MOUSEMOVEMENTY", "_MouseMovementY")                                                                        \
    X(TokenKind::KwExtBuiltin, K__MOUSESHOW, "_MOUSESHOW", "_MouseShow")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__MOUSEWHEEL, "_MOUSEWHEEL", "_MouseWheel")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__MOUSEX, "_MOUSEX", "_MouseX")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__MOUSEY, "_MOUSEY", "_MouseY")                                                                                                \
    X(TokenKind::KwNewHandler, K__NEWHANDLER, "_NEWHANDLER", "_NewHandler")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__NONE, "_NONE", "_None")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__NOTIFYPOPUP, "_NOTIFYPOPUP", "_NotifyPopup")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__NUMLOCK, "_NUMLOCK", "_NumLock")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__OFF, "_OFF", "_Off")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__ONLY, "_ONLY", "_Only")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__ONLYBACKGROUND, "_ONLYBACKGROUND", "_OnlyBackground")                                                                        \
    X(TokenKind::KwExtBuiltin, K__ONTOP, "_ONTOP", "_OnTop")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__OPENCLIENT, "_OPENCLIENT", "_OpenClient")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__OPENCONNECTION, "_OPENCONNECTION", "_OpenConnection")                                                                        \
    X(TokenKind::KwExtBuiltin, K__OPENFILEDIALOG_DOLLAR, "_OPENFILEDIALOG$", "_OpenFileDialog$")                                                               \
    X(TokenKind::KwExtBuiltin, K__OPENHOST, "_OPENHOST", "_OpenHost")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__OS_DOLLAR, "_OS$", "_OS$")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__PALETTECOLOR, "_PALETTECOLOR", "_PaletteColor")                                                                              \
    X(TokenKind::KwExtBuiltin, K__PI, "_PI", "_Pi")                                                                                                            \
    X(TokenKind::KwExtBuiltin, K__PIXELSIZE, "_PIXELSIZE", "_PixelSize")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__PRINTIMAGE, "_PRINTIMAGE", "_PrintImage")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__PRINTMODE, "_PRINTMODE", "_PrintMode")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__PRINTSTRING, "_PRINTSTRING", "_PrintString")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__PRINTWIDTH, "_PRINTWIDTH", "_PrintWidth")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__R2D, "_R2D", "_R2D")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__R2G, "_R2G", "_R2G")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__READBIT, "_READBIT", "_ReadBit")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__READFILE_DOLLAR, "_READFILE$", "_ReadFile$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__RED, "_RED", "_Red")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__RED32, "_RED32", "_Red32")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__RESETBIT, "_RESETBIT", "_ResetBit")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__RESIZE, "_RESIZE", "_Resize")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__RESIZEHEIGHT, "_RESIZEHEIGHT", "_ResizeHeight")                                                                              \
    X(TokenKind::KwExtBuiltin, K__RESIZEWIDTH, "_RESIZEWIDTH", "_ResizeWidth")                                                                                 \
    X(TokenKind::KwExtRetain, K__RETAIN, "_RETAIN", "_Retain")                                                                                                 \
    X(TokenKind::KwExtBuiltin, K__RGB, "_RGB", "_RGB")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__RGB32, "_RGB32", "_RGB32")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__RGBA, "_RGBA", "_RGBA")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__RGBA32, "_RGBA32", "_RGBA32")                                                                                                \
    X(TokenKind::Rol, K__ROL, "_ROL", "_RoL")                                                                                                                  \
    X(TokenKind::Ror, K__ROR, "_ROR", "_RoR")                                                                                                                  \
    X(TokenKind::KwExtBuiltin, K__ROUND, "_ROUND", "_Round")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__SATURATION32, "_SATURATION32", "_Saturation32")                                                                              \
    X(TokenKind::KwExtBuiltin, K__SAVEFILEDIALOG_DOLLAR, "_SAVEFILEDIALOG$", "_SaveFileDialog$")                                                               \
    X(TokenKind::KwExtBuiltin, K__SAVEIMAGE, "_SAVEIMAGE", "_SaveImage")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SCALEDHEIGHT, "_SCALEDHEIGHT", "_ScaledHeight")                                                                              \
    X(TokenKind::KwExtBuiltin, K__SCALEDWIDTH, "_SCALEDWIDTH", "_ScaledWidth")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENCLICK, "_SCREENCLICK", "_ScreenClick")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENEXISTS, "_SCREENEXISTS", "_ScreenExists")                                                                              \
    X(TokenKind::KwExtBuiltin, K__SCREENHIDE, "_SCREENHIDE", "_ScreenHide")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SCREENICON, "_SCREENICON", "_ScreenIcon")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SCREENIMAGE, "_SCREENIMAGE", "_ScreenImage")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENMOVE, "_SCREENMOVE", "_ScreenMove")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SCREENPRINT, "_SCREENPRINT", "_ScreenPrint")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SCREENSHOW, "_SCREENSHOW", "_ScreenShow")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SCREENX, "_SCREENX", "_ScreenX")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SCREENY, "_SCREENY", "_ScreenY")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SCROLLLOCK, "_SCROLLLOCK", "_ScrollLock")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SEAMLESS, "_SEAMLESS", "_Seamless")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SEC, "_SEC", "_Sec")                                                                                                         \
    X(TokenKind::KwExtBuiltin, K__SECH, "_SECH", "_SecH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__SELECTFOLDERDIALOG_DOLLAR, "_SELECTFOLDERDIALOG$", "_SelectFolderDialog$")                                                   \
    X(TokenKind::KwExtBuiltin, K__SETALPHA, "_SETALPHA", "_SetAlpha")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SETBIT, "_SETBIT", "_SetBit")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SHELLHIDE, "_SHELLHIDE", "_ShellHide")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SHA1_DOLLAR, "_SHA1$", "_SHA1$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SHA256_DOLLAR, "_SHA256$", "_SHA256$")                                                                                       \
    X(TokenKind::Shl, K__SHL, "_SHL", "_ShL")                                                                                                                  \
    X(TokenKind::KwShow, K__SHOW, "_SHOW", "_Show")                                                                                                            \
    X(TokenKind::Shr, K__SHR, "_SHR", "_ShR")                                                                                                                  \
    X(TokenKind::KwExtBuiltin, K__SINH, "_SINH", "_SinH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__SMOOTH, "_SMOOTH", "_Smooth")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SMOOTHSHRUNK, "_SMOOTHSHRUNK", "_SmoothShrunk")                                                                              \
    X(TokenKind::KwExtBuiltin, K__SMOOTHSTRETCHED, "_SMOOTHSTRETCHED", "_SmoothStretched")                                                                     \
    X(TokenKind::KwExtBuiltin, K__SNDBAL, "_SNDBAL", "_SndBal")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SNDCLOSE, "_SNDCLOSE", "_SndClose")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SNDCOPY, "_SNDCOPY", "_SndCopy")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDGETPOS, "_SNDGETPOS", "_SndGetPos")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDLEN, "_SNDLEN", "_SndLen")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SNDLIMIT, "_SNDLIMIT", "_SndLimit")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SNDLOOP, "_SNDLOOP", "_SndLoop")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDNEW, "_SNDNEW", "_SndNew")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SNDOPEN, "_SNDOPEN", "_SndOpen")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDOPENRAW, "_SNDOPENRAW", "_SndOpenRaw")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SNDPAUSE, "_SNDPAUSE", "_SndPause")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SNDPAUSED, "_SNDPAUSED", "_SndPaused")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDPLAY, "_SNDPLAY", "_SndPlay")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYCOPY, "_SNDPLAYCOPY", "_SndPlayCopy")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYFILE, "_SNDPLAYFILE", "_SndPlayFile")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDPLAYING, "_SNDPLAYING", "_SndPlaying")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SNDRATE, "_SNDRATE", "_SndRate")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDRAW, "_SNDRAW", "_SndRaw")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SNDRAWBATCH, "_SNDRAWBATCH", "_SndRawBatch")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__SNDRAWDONE, "_SNDRAWDONE", "_SndRawDone")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__SNDRAWLEN, "_SNDRAWLEN", "_SndRawLen")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDSETPOS, "_SNDSETPOS", "_SndSetPos")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__SNDSTOP, "_SNDSTOP", "_SndStop")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__SNDVOL, "_SNDVOL", "_SndVol")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__SOFTWARE, "_SOFTWARE", "_Software")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__SQUAREPIXELS, "_SQUAREPIXELS", "_SquarePixels")                                                                              \
    X(TokenKind::KwExtBuiltin, K__STARTDIR_DOLLAR, "_STARTDIR$", "_StartDir$")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__STATUSCODE, "_STATUSCODE", "_StatusCode")                                                                                    \
    X(TokenKind::KwExtBuiltin, K__STRCMP, "_STRCMP", "_StrCmp")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__STRETCH, "_STRETCH", "_Stretch")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__STRICMP, "_STRICMP", "_StrICmp")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__TANH, "_TANH", "_TanH")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__TITLE_DOLLAR, "_TITLE$", "_Title$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__TOGGLE, "_TOGGLE", "_Toggle")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__TOGGLEBIT, "_TOGGLEBIT", "_ToggleBit")                                                                                       \
    X(TokenKind::KwExtBuiltin, K__TOSTR_DOLLAR, "_TOSTR$", "_ToStr$")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__TOTALDROPPEDFILES, "_TOTALDROPPEDFILES", "_TotalDroppedFiles")                                                               \
    X(TokenKind::KwExtBuiltin, K__TRIM_DOLLAR, "_TRIM$", "_Trim$")                                                                                             \
    X(TokenKind::KwExtBuiltin, K__UCHARPOS, "_UCHARPOS", "_UCharPos")                                                                                          \
    X(TokenKind::KwExtBuiltin, K__UFONTHEIGHT, "_UFONTHEIGHT", "_UFontHeight")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__ULINESPACING, "_ULINESPACING", "_ULineSpacing")                                                                              \
    X(TokenKind::KwExtBuiltin, K__UPRINTSTRING, "_UPRINTSTRING", "_UPrintString")                                                                              \
    X(TokenKind::KwExtBuiltin, K__UPRINTWIDTH, "_UPRINTWIDTH", "_UPrintWidth")                                                                                 \
    X(TokenKind::KwExtBuiltin, K__UPTIME, "_UPTIME", "_UpTime")                                                                                                \
    X(TokenKind::KwExtBuiltin, K__WAVE, "_WAVE", "_Wave")                                                                                                      \
    X(TokenKind::KwExtBuiltin, K__WHEEL, "_WHEEL", "_Wheel")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__WIDTH, "_WIDTH", "_Width")                                                                                                   \
    X(TokenKind::KwExtBuiltin, K__WINDOWHANDLE, "_WINDOWHANDLE", "_WindowHandle")                                                                              \
    X(TokenKind::KwExtBuiltin, K__WINDOWHASFOCUS, "_WINDOWHASFOCUS", "_WindowHasFocus")                                                                        \
    X(TokenKind::KwExtBuiltin, K__WINDOWSIZELIMIT, "_WINDOWSIZELIMIT", "_WindowSizeLimit")                                                                     \
    X(TokenKind::KwExtBuiltin, K__WRITEFILE, "_WRITEFILE", "_WriteFile")                                                                                       \
    X(TokenKind::KwExtAligned, K__ALIGNED, "_ALIGNED", "_Aligned")                                                                                             \
    X(TokenKind::KwExtPacked, K__PACKED, "_PACKED", "_Packed")                                                                                                 \
    X(TokenKind::KwExtDynamic, K__DYNAMIC, "_DYNAMIC", "_Dynamic")                                                                                             \
    X(TokenKind::KwExtStatic, K__STATIC, "_STATIC", "_Static")                                                                                                 \
    X(TokenKind::KwExtEnum, K__ENUM, "_ENUM", "_Enum")

#define QBC_KEYWORD_EXTRA(X)                                                                                                                                   \
    X(K_B, "B", "B")                                                                                                                                           \
    X(K_BF, "BF", "BF")                                                                                                                                        \
    X(K_DYNAMIC, "DYNAMIC", "Dynamic")                                                                                                                         \
    X(K_ELEMENTSIZE, "ELEMENTSIZE", "ElementSize")                                                                                                             \
    X(K_IMAGE, "IMAGE", "Image")                                                                                                                               \
    X(K_OFFSET, "OFFSET", "Offset")                                                                                                                            \
    X(K_SIZE, "SIZE", "Size")                                                                                                                                  \
    X(K_TYPEFIELDS, "TYPEFIELDS", "TypeFields")                                                                                                                \
    X(K__GL, "_GL", "_GL")

    enum class KeywordCaseStyle : uint8_t {
        Upper = 0,
        Lower = 1,
        Camel = 2,
    };

    // Named string constants for keywords, builtins, and extra identifiers.
    namespace Keyword {
        // clang-format off
        #define QBC_KEYWORD_CONST(kind, ident, text, camel) inline constexpr std::string_view ident = text;
        #define QBC_KEYWORD_EXTRA_CONST(ident, text, camel) inline constexpr std::string_view ident = text;
        QBC_KEYWORD_LIST(QBC_KEYWORD_CONST)
        QBC_KEYWORD_EXTRA(QBC_KEYWORD_EXTRA_CONST)
        #undef QBC_KEYWORD_CONST
        #undef QBC_KEYWORD_EXTRA_CONST
        // clang-format on
    } // namespace Keyword

    // Lexer keyword table: string -> TokenKind. Generated from QBC_KEYWORD_LIST.
    inline constexpr auto KeywordEntries = std::to_array<std::pair<std::string_view, TokenKind>>({
    // clang-format off
        #define QBC_KEYWORD_ENTRY(kind, ident, text, camel) std::pair<std::string_view, TokenKind>{ text, kind },
        QBC_KEYWORD_LIST(QBC_KEYWORD_ENTRY)
        #undef QBC_KEYWORD_ENTRY
        // clang-format on
    });

    // Canonical CamelCase spellings for keywords, builtins, metacommands, and extra qualifiers.
    inline constexpr auto KeywordCamelEntries = std::to_array<std::pair<std::string_view, std::string_view>>({
    // clang-format off
        #define QBC_KEYWORD_CAMEL_ENTRY(kind, ident, text, camel) std::pair<std::string_view, std::string_view>{ text, camel },
        #define QBC_KEYWORD_EXTRA_CAMEL_ENTRY(ident, text, camel) std::pair<std::string_view, std::string_view>{ text, camel },
        QBC_KEYWORD_LIST(QBC_KEYWORD_CAMEL_ENTRY)
        QBC_KEYWORD_EXTRA(QBC_KEYWORD_EXTRA_CAMEL_ENTRY)
        #undef QBC_KEYWORD_CAMEL_ENTRY
        #undef QBC_KEYWORD_EXTRA_CAMEL_ENTRY
        // clang-format on
    });

    [[nodiscard]] inline std::string_view LookupCamelKeyword(std::string_view upper) {
        static const std::unordered_map<std::string_view, std::string_view> table = [] {
            std::unordered_map<std::string_view, std::string_view> m;
            m.reserve(KeywordCamelEntries.size());
            for (const auto &[upperText, camelText] : KeywordCamelEntries) {
                m.emplace(upperText, camelText);
            }
            return m;
        }();

        auto it = table.find(upper);
        return it == table.end() ? std::string_view{} : it->second;
    }

    [[nodiscard]] inline std::string FormatKeywordText(std::string_view upper, KeywordCaseStyle style) {
        if (style == KeywordCaseStyle::Upper) {
            return std::string(upper);
        }
        if (style == KeywordCaseStyle::Lower) {
            return QBX::String::ToLower(upper);
        }
        std::string_view camel = LookupCamelKeyword(upper);
        if (!camel.empty()) {
            return std::string(camel);
        }
        std::string result = QBX::String::ToLower(upper);
        for (char &ch : result) {
            if (ch >= 'a' && ch <= 'z') {
                ch = static_cast<char>(ch - ('a' - 'A'));
                break;
            }
        }
        return result;
    }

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
        if (kind >= TokenKind::MetaIf && kind <= TokenKind::MetaWarning) {
            return KeywordClass::Meta;
        }
        return KeywordClass::None;
    }

    // Convenience alias for the Lexer.
    [[nodiscard]] inline TokenKind LookupKeyword(std::string_view upper) {
        return KeywordFromName(upper);
    }

} // namespace QBC
