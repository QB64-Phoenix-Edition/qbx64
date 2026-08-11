// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "type_system.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace QBC {

    struct TransparentStringHash {
        using is_transparent = void;

        std::size_t operator()(std::string_view sv) const {
            return std::hash<std::string_view>{}(sv);
        }

        std::size_t operator()(const std::string &s) const {
            return std::hash<std::string>{}(s);
        }
    };

    // Canonical identifier for built-in functions/variables that need custom
    // semantic analysis beyond a simple return-type lookup.
    enum class BuiltinId : uint32_t {
        None,
        Len,
        Lbound,
        Ubound,
        Sadd,
        Varptr,
        Varseg,
        Inp,
        Offset,
        Mem,
        MemImage,
        MemGet,
        Embedded,
        Eof,
        Lof,
        Loc,
        Line,
        NewImage,
        Dest,
        Source,
        FreeImage,
        Screen,
        OpenHost,
        OpenClient,
        Iif,
        Rol,
        Ror,
        Mid,
        AcceptFileDrop,
        AllowFullscreen,
        AutoDisplay,
        Display,
        Alpha,
        Red,
        Green,
        Blue,
        BackgroundColor,
        ForegroundColor,
        Adler32,
        Crc32,
        Md5,
        Sha1,
        Sha256,
        Base64Encode,
        Base64Decode,
        ASinh,
        ATanh,
        Atan2,
        Sin,
        Cos,
        Tan,
        Atn,
        Log,
        Exp,
        Sqrt,
        Abs,
        Sgn,
        Int,
        Fix,
        Round,
        Ceil,
        Pi,
        ACos,
        ACosh,
        ASin,
        ArcSec,
        ArcCot,
        ArcCsc,
        Sec,
        Csc,
        Cot,
        Sech,
        Csch,
        Coth,
        D2R,
        D2G,
        R2D,
        R2G,
        G2D,
        G2R,
        Rnd,
        CInt,
        CLng,
        CSng,
        CDbl,
    };

    struct BuiltinInfo {
        BuiltinId id = BuiltinId::None;
        std::shared_ptr<TypeRef> returnType; // nullptr for statements / unresolved
    };

    class Builtins {
      public:
        [[nodiscard]] static const Builtins &Get() {
            static const Builtins instance;
            return instance;
        }

        [[nodiscard]] const BuiltinInfo *Lookup(std::string_view upper) const {
            auto it = builtins_.find(upper);
            return it == builtins_.end() ? nullptr : &it->second;
        }

        [[nodiscard]] BuiltinId Classify(std::string_view upper) const {
            if (const BuiltinInfo *info = Lookup(upper)) {
                return info->id;
            }
            return BuiltinId::None;
        }

        [[nodiscard]] std::shared_ptr<TypeRef> ReturnType(std::string_view upper) const {
            if (const BuiltinInfo *info = Lookup(upper)) {
                return info->returnType;
            }
            return nullptr;
        }

      private:
        Builtins() {
            Initialize();
        }

        std::unordered_map<std::string, BuiltinInfo, TransparentStringHash, std::equal_to<>> builtins_;

        void Add(std::string_view upper, BuiltinId id, std::shared_ptr<TypeRef> type) {
            builtins_.emplace(upper, BuiltinInfo{id, std::move(type)});
        }

        void Add(std::string_view upper, std::shared_ptr<TypeRef> type) {
            Add(upper, BuiltinId::None, std::move(type));
        }

        void AddString(std::string_view upper) {
            Add(upper, BuiltinType::String());
        }

        void AddInteger(std::string_view upper) {
            Add(upper, BuiltinType::Integer());
        }

        void AddLong(std::string_view upper) {
            Add(upper, BuiltinType::Long());
        }

        void AddSingle(std::string_view upper) {
            Add(upper, BuiltinType::Single());
        }

        void AddDouble(std::string_view upper) {
            Add(upper, BuiltinType::Double());
        }

        void AddUnsignedLong(std::string_view upper) {
            Add(upper, BuiltinType::UnsignedLong());
        }

        void AddInteger64(std::string_view upper) {
            Add(upper, BuiltinType::Integer64());
        }

        void AddUnsignedInteger64(std::string_view upper) {
            Add(upper, BuiltinType::UnsignedInt64());
        }

        void AddMem(std::string_view upper) {
            Add(upper, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
        }

        void Initialize() {
            // ── Special-cased builtins first (these override the generic type tables) ──
            Add(Keyword::K_LEN, BuiltinId::Len, BuiltinType::Long());
            Add(Keyword::K_LBOUND, BuiltinId::Lbound, BuiltinType::Long());
            Add(Keyword::K_UBOUND, BuiltinId::Ubound, BuiltinType::Long());
            Add(Keyword::K_SADD, BuiltinId::Sadd, BuiltinType::Long());
            Add(Keyword::K_VARPTR, BuiltinId::Varptr, BuiltinType::Long());
            Add(Keyword::K_VARSEG, BuiltinId::Varseg, BuiltinType::Long());
            Add(Keyword::K_INP, BuiltinId::Inp, BuiltinType::Integer());
            Add(Keyword::K_INP_DOLLAR, BuiltinId::Inp, BuiltinType::Integer());
            Add(Keyword::K__OFFSET, BuiltinId::Offset, BuiltinType::UnsignedInt64());
            Add(Keyword::K__MEM, BuiltinId::Mem, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__MEMIMAGE, BuiltinId::MemImage, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__MEMGET, BuiltinId::MemGet, nullptr);
            Add(Keyword::K__EMBEDDED_DOLLAR, BuiltinId::Embedded, BuiltinType::String());
            Add(Keyword::K_EOF, BuiltinId::Eof, BuiltinType::Integer());
            Add(Keyword::K_LOF, BuiltinId::Lof, BuiltinType::Integer64());
            Add(Keyword::K_LOC, BuiltinId::Loc, BuiltinType::Integer());
            Add(Keyword::K_LINE, BuiltinId::Line, BuiltinType::Integer());
            Add(Keyword::K__NEWIMAGE, BuiltinId::NewImage, BuiltinType::Long());
            Add(Keyword::K__DEST, BuiltinId::Dest, BuiltinType::Long());
            Add(Keyword::K__SOURCE, BuiltinId::Source, BuiltinType::Long());
            Add(Keyword::K__FREEIMAGE, BuiltinId::FreeImage, BuiltinType::Long());
            Add(Keyword::K_SCREEN, BuiltinId::Screen, BuiltinType::Long());
            Add(Keyword::K__OPENHOST, BuiltinId::OpenHost, BuiltinType::Long());
            Add(Keyword::K__OPENCLIENT, BuiltinId::OpenClient, BuiltinType::Long());
            Add(Keyword::K__IIF, BuiltinId::Iif, nullptr);
            Add(Keyword::K__ROL, BuiltinId::Rol, nullptr);
            Add(Keyword::K__ROR, BuiltinId::Ror, nullptr);
            Add(Keyword::K_MID_DOLLAR, BuiltinId::Mid, BuiltinType::String());
            Add(Keyword::K_MID, BuiltinId::Mid, BuiltinType::String());
            Add(Keyword::K__ACCEPTFILEDROP, BuiltinId::AcceptFileDrop, nullptr);
            Add(Keyword::K__ALLOWFULLSCREEN, BuiltinId::AllowFullscreen, nullptr);
            Add(Keyword::K__AUTODISPLAY, BuiltinId::AutoDisplay, BuiltinType::Long());
            Add(Keyword::K__DISPLAY, BuiltinId::Display, BuiltinType::Long());
            Add(Keyword::K__ALPHA, BuiltinId::Alpha, BuiltinType::Long());
            Add(Keyword::K__RED, BuiltinId::Red, BuiltinType::Long());
            Add(Keyword::K__GREEN, BuiltinId::Green, BuiltinType::Long());
            Add(Keyword::K__BLUE, BuiltinId::Blue, BuiltinType::Long());
            Add(Keyword::K__BACKGROUNDCOLOR, BuiltinId::BackgroundColor, BuiltinType::UnsignedLong());
            Add(Keyword::K__ADLER32, BuiltinId::Adler32, BuiltinType::Long());
            Add(Keyword::K__CRC32, BuiltinId::Crc32, BuiltinType::Long());
            Add(Keyword::K__MD5_DOLLAR, BuiltinId::Md5, BuiltinType::String());
            Add(Keyword::K__SHA1_DOLLAR, BuiltinId::Sha1, BuiltinType::String());
            Add(Keyword::K__SHA256_DOLLAR, BuiltinId::Sha256, BuiltinType::String());
            Add(Keyword::K__BASE64ENCODE_DOLLAR, BuiltinId::Base64Encode, BuiltinType::String());
            Add(Keyword::K__BASE64DECODE_DOLLAR, BuiltinId::Base64Decode, BuiltinType::String());
            Add(Keyword::K__ASINH, BuiltinId::ASinh, BuiltinType::Double());
            Add(Keyword::K__ATANH, BuiltinId::ATanh, BuiltinType::Double());
            Add(Keyword::K__ATAN2, BuiltinId::Atan2, BuiltinType::Double());

            // ── String functions / variables ──
            AddString(Keyword::K_CHR_DOLLAR);
            AddString(Keyword::K_CHR);
            AddString(Keyword::K_LEFT_DOLLAR);
            AddString(Keyword::K_LEFT);
            AddString(Keyword::K_RIGHT_DOLLAR);
            AddString(Keyword::K_RIGHT);
            AddString(Keyword::K_SPACE_DOLLAR);
            AddString(Keyword::K_SPACE);
            AddString(Keyword::K_STR_DOLLAR);
            AddString(Keyword::K_STR);
            AddString(Keyword::K_UCASE_DOLLAR);
            AddString(Keyword::K_UCASE);
            AddString(Keyword::K_LCASE_DOLLAR);
            AddString(Keyword::K_LCASE);
            AddString(Keyword::K__TRIM_DOLLAR);
            AddString(Keyword::K__TRIM);
            AddString(Keyword::K_TRIM_DOLLAR);
            AddString(Keyword::K_TRIM);
            AddString(Keyword::K_STRING_DOLLAR);
            AddString(Keyword::K_HEX_DOLLAR);
            AddString(Keyword::K_HEX);
            AddString(Keyword::K__BIN_DOLLAR);
            AddString(Keyword::K_BIN_DOLLAR);
            AddString(Keyword::K_BIN);
            AddString(Keyword::K_INPUT_DOLLAR);
            AddString(Keyword::K_LTRIM_DOLLAR);
            AddString(Keyword::K_RTRIM_DOLLAR);
            AddString(Keyword::K_COMMAND_DOLLAR);
            AddString(Keyword::K_COMMAND);
            AddString(Keyword::K_ENVIRON_DOLLAR);
            AddString(Keyword::K__READFILE);
            AddString(Keyword::K__FILES);
            AddString(Keyword::K__FILES_DOLLAR);
            AddString(Keyword::K__INCLERRORFILE_DOLLAR);
            AddString(Keyword::K__ERRORFILE_DOLLAR);
            AddString(Keyword::K__ERRORMESSAGE_DOLLAR);
            AddString(Keyword::K__ERROR_DOLLAR);
            AddString(Keyword::K_MKI_DOLLAR);
            AddString(Keyword::K_MKL_DOLLAR);
            AddString(Keyword::K_MKS_DOLLAR);
            AddString(Keyword::K_MKD_DOLLAR);
            AddString(Keyword::K_MKSMBF_DOLLAR);
            AddString(Keyword::K_MKDMBF_DOLLAR);
            AddString(Keyword::K_OCT_DOLLAR);
            AddString(Keyword::K_INKEY_DOLLAR);
            AddString(Keyword::K_DATE_DOLLAR);
            AddString(Keyword::K_TIME_DOLLAR);
            AddString(Keyword::K_CURDIR);
            AddString(Keyword::K_CURDIR_DOLLAR);
            AddString(Keyword::K__STARTDIR);
            AddString(Keyword::K__STARTDIR_DOLLAR);
            AddString(Keyword::K__TITLE_DOLLAR);
            AddString(Keyword::K__DEVICE_DOLLAR);

            // ── Integer functions ──
            Add(Keyword::K_CINT, BuiltinId::CInt, BuiltinType::Integer());
            AddInteger(Keyword::K_CVI);
            AddInteger(Keyword::K_CVSMBF);

            // ── Long functions ──
            AddLong(Keyword::K_CVL);
            Add(Keyword::K_CLNG, BuiltinId::CLng, BuiltinType::Long());
            AddLong(Keyword::K_SHELL);
            AddLong(Keyword::K_FREEFILE);
            AddLong(Keyword::K_ERR);
            AddLong(Keyword::K_ERL);
            AddLong(Keyword::K__ERRORLINE);
            AddLong(Keyword::K__INCLERRORLINE);
            AddLong(Keyword::K__WIDTH);
            AddLong(Keyword::K__HEIGHT);
            AddLong(Keyword::K__PIXELSIZE);
            AddLong(Keyword::K_POINT);
            AddLong(Keyword::K_PEEK);
            AddLong(Keyword::K_ASC);
            AddLong(Keyword::K_INSTR);
            AddLong(Keyword::K_INSTR_DOLLAR);
            AddLong(Keyword::K__RGB);
            AddLong(Keyword::K__RGBA);
            AddLong(Keyword::K__RGB32);
            AddLong(Keyword::K__KEYDOWN);
            AddLong(Keyword::K__MOUSEBUTTON);
            AddLong(Keyword::K__MOUSEINPUT);
            AddLong(Keyword::K__MOUSEWHEEL);
            AddLong(Keyword::K__RESIZE);
            AddLong(Keyword::K__RESIZEWIDTH);
            AddLong(Keyword::K__RESIZEHEIGHT);
            AddLong(Keyword::K__RED32);
            AddLong(Keyword::K__GREEN32);
            AddLong(Keyword::K__BLUE32);
            AddLong(Keyword::K__ALPHA32);
            AddLong(Keyword::K__HUE32);
            AddLong(Keyword::K__SATURATION32);
            AddLong(Keyword::K__BRIGHTNESS32);
            AddLong(Keyword::K__PALETTECOLOR);
            AddLong(Keyword::K__LOADIMAGE);
            AddLong(Keyword::K__SNDOPEN);
            AddLong(Keyword::K__FILEEXISTS);
            AddLong(Keyword::K__DIREXISTS);
            AddLong(Keyword::K__SCREENX);
            AddLong(Keyword::K__SCREENY);
            AddLong(Keyword::K_SCREENX);
            AddLong(Keyword::K_SCREENY);
            AddLong(Keyword::K_SCREENWIDTH);
            AddLong(Keyword::K_SCREENHEIGHT);
            AddLong(Keyword::K_FONTWIDTH);
            AddLong(Keyword::K_FONTHEIGHT);
            AddLong(Keyword::K__SCREENEXISTS);
            AddLong(Keyword::K__SCREENICON);
            AddLong(Keyword::K__DESKTOPWIDTH);
            AddLong(Keyword::K__DESKTOPHEIGHT);
            AddLong(Keyword::K__WINDOWHANDLE);
            AddLong(Keyword::K__WINDOWHASFOCUS);
            AddLong(Keyword::K__CONSOLE);
            AddLong(Keyword::K__MOUSEX);
            AddLong(Keyword::K__MOUSEY);
            AddLong(Keyword::K_COMMANDCOUNT);
            AddLong(Keyword::K_HEIGHT);
            AddLong(Keyword::K__DEVICES);
            AddLong(Keyword::K__DEVICEINPUT);
            AddLong(Keyword::K__LASTAXIS);
            AddLong(Keyword::K__LASTBUTTON);
            AddLong(Keyword::K__LASTWHEEL);
            AddLong(Keyword::K__BUTTON);
            AddLong(Keyword::K__BUTTONCHANGE);
            AddLong(Keyword::K__WHEEL);

            // ── Unsigned long functions ──
            AddUnsignedLong(Keyword::K__RGBA32);
            AddUnsignedLong(Keyword::K__HSB32);
            AddUnsignedLong(Keyword::K__HSBA32);

            // ── 64-bit integer ──
            // (LOF is special-cased above)

            // ── Single functions ──
            AddSingle(Keyword::K_CVS);
            Add(Keyword::K_RND, BuiltinId::Rnd, BuiltinType::Single());
            Add(Keyword::K_CSNG, BuiltinId::CSng, BuiltinType::Single());
            AddSingle(Keyword::K_FRE);
            AddSingle(Keyword::K_UBYTE);
            AddSingle(Keyword::K__AXIS);

            // ── Double functions ──
            AddDouble(Keyword::K_CVD);
            AddDouble(Keyword::K_CVDMBF);
            AddDouble(Keyword::K_TIMER);
            AddDouble(Keyword::K_VAL);
            Add(Keyword::K__PI, BuiltinId::Pi, BuiltinType::Double());
            Add(Keyword::K__ACOS, BuiltinId::ACos, BuiltinType::Double());
            Add(Keyword::K__ACOSH, BuiltinId::ACosh, BuiltinType::Double());
            Add(Keyword::K__ASIN, BuiltinId::ASin, BuiltinType::Double());
            Add(Keyword::K__ARCSEC, BuiltinId::ArcSec, BuiltinType::Double());
            Add(Keyword::K__ARCCOT, BuiltinId::ArcCot, BuiltinType::Double());
            Add(Keyword::K__ARCCSC, BuiltinId::ArcCsc, BuiltinType::Double());
            Add(Keyword::K__SECH, BuiltinId::Sech, BuiltinType::Double());
            Add(Keyword::K__CSCH, BuiltinId::Csch, BuiltinType::Double());
            Add(Keyword::K__COTH, BuiltinId::Coth, BuiltinType::Double());
            Add(Keyword::K_COS, BuiltinId::Cos, BuiltinType::Double());
            Add(Keyword::K_SIN, BuiltinId::Sin, BuiltinType::Double());
            Add(Keyword::K_TAN, BuiltinId::Tan, BuiltinType::Double());
            Add(Keyword::K_LOG, BuiltinId::Log, BuiltinType::Double());
            Add(Keyword::K_EXP, BuiltinId::Exp, BuiltinType::Double());
            Add(Keyword::K_ATN, BuiltinId::Atn, BuiltinType::Double());
            Add(Keyword::K__D2R, BuiltinId::D2R, BuiltinType::Double());
            Add(Keyword::K__D2G, BuiltinId::D2G, BuiltinType::Double());
            Add(Keyword::K__R2D, BuiltinId::R2D, BuiltinType::Double());
            Add(Keyword::K__R2G, BuiltinId::R2G, BuiltinType::Double());
            Add(Keyword::K__G2D, BuiltinId::G2D, BuiltinType::Double());
            Add(Keyword::K__G2R, BuiltinId::G2R, BuiltinType::Double());
            Add(Keyword::K__SEC, BuiltinId::Sec, BuiltinType::Double());
            Add(Keyword::K__CSC, BuiltinId::Csc, BuiltinType::Double());
            Add(Keyword::K__COT, BuiltinId::Cot, BuiltinType::Double());
            Add(Keyword::K_SQR, BuiltinId::Sqrt, BuiltinType::Double());
            Add(Keyword::K_ABS, BuiltinId::Abs, BuiltinType::Double());
            Add(Keyword::K_SGN, BuiltinId::Sgn, BuiltinType::Long());
            Add(Keyword::K_CDBL, BuiltinId::CDbl, BuiltinType::Double());
            Add(Keyword::K_INT, BuiltinId::Int, BuiltinType::Double());
            Add(Keyword::K_FIX, BuiltinId::Fix, BuiltinType::Double());
            Add(Keyword::K__ROUND, BuiltinId::Round, BuiltinType::Double());
            Add(Keyword::K__CEIL, BuiltinId::Ceil, BuiltinType::Double());
        }
    };

} // namespace QBC
