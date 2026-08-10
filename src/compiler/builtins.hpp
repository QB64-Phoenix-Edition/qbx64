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
            Add("LEN", BuiltinId::Len, BuiltinType::Long());
            Add("LBOUND", BuiltinId::Lbound, BuiltinType::Long());
            Add("UBOUND", BuiltinId::Ubound, BuiltinType::Long());
            Add("SADD", BuiltinId::Sadd, BuiltinType::Long());
            Add("VARPTR", BuiltinId::Varptr, BuiltinType::Long());
            Add("VARSEG", BuiltinId::Varseg, BuiltinType::Long());
            Add("INP", BuiltinId::Inp, BuiltinType::Integer());
            Add("INP$", BuiltinId::Inp, BuiltinType::Integer());
            Add("_OFFSET", BuiltinId::Offset, BuiltinType::UnsignedInt64());
            Add("_MEM", BuiltinId::Mem, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add("_MEMIMAGE", BuiltinId::MemImage, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add("_MEMGET", BuiltinId::MemGet, nullptr);
            Add("_EMBEDDED$", BuiltinId::Embedded, BuiltinType::String());
            Add("EOF", BuiltinId::Eof, BuiltinType::Integer());
            Add("LOF", BuiltinId::Lof, BuiltinType::Integer64());
            Add("LOC", BuiltinId::Loc, BuiltinType::Integer());
            Add("LINE", BuiltinId::Line, BuiltinType::Integer());
            Add("_NEWIMAGE", BuiltinId::NewImage, BuiltinType::Long());
            Add("_DEST", BuiltinId::Dest, BuiltinType::Long());
            Add("_SOURCE", BuiltinId::Source, BuiltinType::Long());
            Add("_FREEIMAGE", BuiltinId::FreeImage, BuiltinType::Long());
            Add("SCREEN", BuiltinId::Screen, BuiltinType::Long());
            Add("_OPENHOST", BuiltinId::OpenHost, BuiltinType::Long());
            Add("_OPENCLIENT", BuiltinId::OpenClient, BuiltinType::Long());
            Add("_IIF", BuiltinId::Iif, nullptr);
            Add("_ROL", BuiltinId::Rol, nullptr);
            Add("_ROR", BuiltinId::Ror, nullptr);
            Add("MID$", BuiltinId::Mid, BuiltinType::String());
            Add("MID", BuiltinId::Mid, BuiltinType::String());
            Add("_ACCEPTFILEDROP", BuiltinId::AcceptFileDrop, nullptr);
            Add("_ALLOWFULLSCREEN", BuiltinId::AllowFullscreen, nullptr);
            Add("_AUTODISPLAY", BuiltinId::AutoDisplay, BuiltinType::Long());
            Add("_DISPLAY", BuiltinId::Display, BuiltinType::Long());
            Add("_ALPHA", BuiltinId::Alpha, BuiltinType::Long());
            Add("_RED", BuiltinId::Red, BuiltinType::Long());
            Add("_GREEN", BuiltinId::Green, BuiltinType::Long());
            Add("_BLUE", BuiltinId::Blue, BuiltinType::Long());
            Add("_ADLER32", BuiltinId::Adler32, BuiltinType::Long());
            Add("_CRC32", BuiltinId::Crc32, BuiltinType::Long());
            Add("_MD5$", BuiltinId::Md5, BuiltinType::String());
            Add("_SHA1$", BuiltinId::Sha1, BuiltinType::String());
            Add("_SHA256$", BuiltinId::Sha256, BuiltinType::String());
            Add("_BASE64ENCODE$", BuiltinId::Base64Encode, BuiltinType::String());
            Add("_BASE64DECODE$", BuiltinId::Base64Decode, BuiltinType::String());
            Add("_ASINH", BuiltinId::ASinh, BuiltinType::Double());
            Add("_ATANH", BuiltinId::ATanh, BuiltinType::Double());
            Add("_ATAN2", BuiltinId::Atan2, BuiltinType::Double());

            // ── String functions / variables ──
            AddString("CHR$");
            AddString("CHR");
            AddString("LEFT$");
            AddString("LEFT");
            AddString("RIGHT$");
            AddString("RIGHT");
            AddString("SPACE$");
            AddString("SPACE");
            AddString("STR$");
            AddString("STR");
            AddString("UCASE$");
            AddString("UCASE");
            AddString("LCASE$");
            AddString("LCASE");
            AddString("_TRIM$");
            AddString("_TRIM");
            AddString("TRIM$");
            AddString("TRIM");
            AddString("STRING$");
            AddString("HEX$");
            AddString("HEX");
            AddString("_BIN$");
            AddString("BIN$");
            AddString("BIN");
            AddString("INPUT$");
            AddString("LTRIM$");
            AddString("RTRIM$");
            AddString("COMMAND$");
            AddString("COMMAND");
            AddString("ENVIRON$");
            AddString("_READFILE");
            AddString("_FILES");
            AddString("_FILES$");
            AddString("_INCLERRORFILE$");
            AddString("_ERRORFILE$");
            AddString("_ERRORMESSAGE$");
            AddString("_ERROR$");
            AddString("MKI$");
            AddString("MKL$");
            AddString("MKS$");
            AddString("MKD$");
            AddString("MKSMBF$");
            AddString("MKDMBF$");
            AddString("OCT$");
            AddString("INKEY$");
            AddString("DATE$");
            AddString("TIME$");
            AddString("CURDIR");
            AddString("CURDIR$");
            AddString("_STARTDIR");
            AddString("_STARTDIR$");
            AddString("_TITLE$");

            // ── Integer functions ──
            Add("CINT", BuiltinId::CInt, BuiltinType::Integer());
            AddInteger("CVI");
            AddInteger("CVSMBF");

            // ── Long functions ──
            AddLong("CVL");
            Add("CLNG", BuiltinId::CLng, BuiltinType::Long());
            AddLong("SHELL");
            AddLong("FREEFILE");
            AddLong("ERR");
            AddLong("ERL");
            AddLong("_ERRORLINE");
            AddLong("_INCLERRORLINE");
            AddLong("_WIDTH");
            AddLong("_HEIGHT");
            AddLong("_PIXELSIZE");
            AddLong("POINT");
            AddLong("PEEK");
            AddLong("ASC");
            AddLong("INSTR");
            AddLong("INSTR$");
            AddLong("_RGB");
            AddLong("_RGBA");
            AddLong("_RGB32");
            AddLong("_KEYDOWN");
            AddLong("_MOUSEBUTTON");
            AddLong("_MOUSEINPUT");
            AddLong("_MOUSEWHEEL");
            AddLong("_RESIZE");
            AddLong("_RESIZEWIDTH");
            AddLong("_RESIZEHEIGHT");
            AddLong("_RED32");
            AddLong("_GREEN32");
            AddLong("_BLUE32");
            AddLong("_ALPHA32");
            AddLong("_HUE32");
            AddLong("_SATURATION32");
            AddLong("_BRIGHTNESS32");
            AddLong("_PALETTECOLOR");
            AddLong("_LOADIMAGE");
            AddLong("_SNDOPEN");
            AddLong("_FILEEXISTS");
            AddLong("_DIREXISTS");
            AddLong("_SCREENX");
            AddLong("_SCREENY");
            AddLong("SCREENX");
            AddLong("SCREENY");
            AddLong("SCREENWIDTH");
            AddLong("SCREENHEIGHT");
            AddLong("FONTWIDTH");
            AddLong("FONTHEIGHT");
            AddLong("_SCREENEXISTS");
            AddLong("_SCREENICON");
            AddLong("_DESKTOPWIDTH");
            AddLong("_DESKTOPHEIGHT");
            AddLong("_WINDOWHANDLE");
            AddLong("_WINDOWHASFOCUS");
            AddLong("_CONSOLE");
            AddLong("_MOUSEX");
            AddLong("_MOUSEY");
            AddLong("COMMANDCOUNT");
            AddLong("HEIGHT");

            // ── Unsigned long functions ──
            AddUnsignedLong("_RGBA32");
            AddUnsignedLong("_HSB32");
            AddUnsignedLong("_HSBA32");

            // ── 64-bit integer ──
            // (LOF is special-cased above)

            // ── Single functions ──
            AddSingle("CVS");
            Add("RND", BuiltinId::Rnd, BuiltinType::Single());
            Add("CSNG", BuiltinId::CSng, BuiltinType::Single());
            AddSingle("FRE");
            AddSingle("UBYTE");

            // ── Double functions ──
            AddDouble("CVD");
            AddDouble("CVDMBF");
            AddDouble("TIMER");
            AddDouble("VAL");
            Add("_PI", BuiltinId::Pi, BuiltinType::Double());
            Add("_ACOS", BuiltinId::ACos, BuiltinType::Double());
            Add("_ACOSH", BuiltinId::ACosh, BuiltinType::Double());
            Add("_ASIN", BuiltinId::ASin, BuiltinType::Double());
            Add("_ARCSEC", BuiltinId::ArcSec, BuiltinType::Double());
            Add("_ARCCOT", BuiltinId::ArcCot, BuiltinType::Double());
            Add("_ARCCSC", BuiltinId::ArcCsc, BuiltinType::Double());
            Add("_SECH", BuiltinId::Sech, BuiltinType::Double());
            Add("_CSCH", BuiltinId::Csch, BuiltinType::Double());
            Add("_COTH", BuiltinId::Coth, BuiltinType::Double());
            Add("COS", BuiltinId::Cos, BuiltinType::Double());
            Add("SIN", BuiltinId::Sin, BuiltinType::Double());
            Add("TAN", BuiltinId::Tan, BuiltinType::Double());
            Add("LOG", BuiltinId::Log, BuiltinType::Double());
            Add("EXP", BuiltinId::Exp, BuiltinType::Double());
            Add("ATN", BuiltinId::Atn, BuiltinType::Double());
            Add("_D2R", BuiltinId::D2R, BuiltinType::Double());
            Add("_D2G", BuiltinId::D2G, BuiltinType::Double());
            Add("_R2D", BuiltinId::R2D, BuiltinType::Double());
            Add("_R2G", BuiltinId::R2G, BuiltinType::Double());
            Add("_G2D", BuiltinId::G2D, BuiltinType::Double());
            Add("_G2R", BuiltinId::G2R, BuiltinType::Double());
            Add("_SEC", BuiltinId::Sec, BuiltinType::Double());
            Add("_CSC", BuiltinId::Csc, BuiltinType::Double());
            Add("_COT", BuiltinId::Cot, BuiltinType::Double());
            Add("SQR", BuiltinId::Sqrt, BuiltinType::Double());
            Add("ABS", BuiltinId::Abs, BuiltinType::Double());
            Add("SGN", BuiltinId::Sgn, BuiltinType::Long());
            Add("CDBL", BuiltinId::CDbl, BuiltinType::Double());
            Add("INT", BuiltinId::Int, BuiltinType::Double());
            Add("FIX", BuiltinId::Fix, BuiltinType::Double());
            Add("_ROUND", BuiltinId::Round, BuiltinType::Double());
            Add("_CEIL", BuiltinId::Ceil, BuiltinType::Double());
        }
    };

} // namespace QBC
