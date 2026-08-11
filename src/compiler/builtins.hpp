// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "builtin_id.hpp"
#include "type_system.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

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
    // BuiltinId is defined in builtin_id.hpp.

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

        [[nodiscard]] const BuiltinInfo *Lookup(BuiltinId id) const {
            const uint32_t index = static_cast<uint32_t>(id);
            return index < byId_.size() ? byId_[index] : nullptr;
        }

        [[nodiscard]] std::shared_ptr<TypeRef> ReturnType(BuiltinId id) const {
            const BuiltinInfo *info = Lookup(id);
            return info ? info->returnType : nullptr;
        }

        // Returns true if `base` (without a type suffix) has a string builtin
        // counterpart (e.g. "CHR" -> "CHR$" or "_TRIM" -> "_TRIM$").
        [[nodiscard]] bool IsStringBuiltinBase(std::string_view base) const {
            std::string suffixed(base);
            suffixed.push_back('$');
            auto it = builtins_.find(suffixed);
            return it != builtins_.end() && it->second.returnType && it->second.returnType->IsString();
        }

      private:
        std::unordered_map<std::string, BuiltinInfo, TransparentStringHash, std::equal_to<>> builtins_;
        std::vector<const BuiltinInfo *> byId_;

        Builtins() {
            Initialize();
            BuildById();
        }

        void BuildById() {
            uint32_t maxId = 0;
            for (const auto &[name, info] : builtins_) {
                (void)name;
                const uint32_t id = static_cast<uint32_t>(info.id);
                if (id > maxId) {
                    maxId = id;
                }
            }
            byId_.assign(static_cast<std::size_t>(maxId) + 1, nullptr);
            for (const auto &[name, info] : builtins_) {
                (void)name;
                if (info.id != BuiltinId::None) {
                    byId_[static_cast<std::size_t>(info.id)] = &info;
                }
            }
        }

        void Add(std::string_view upper, BuiltinId id, std::shared_ptr<TypeRef> type) {
            builtins_.emplace(upper, BuiltinInfo{id, std::move(type)});
        }

        void AddString(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::String());
        }

        void AddInteger(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Integer());
        }

        void AddLong(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Long());
        }

        void AddSingle(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Single());
        }

        void AddDouble(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Double());
        }

        void AddUnsignedLong(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::UnsignedLong());
        }

        void AddInteger64(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Integer64());
        }

        void AddUnsignedInteger64(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::UnsignedInt64());
        }

        void AddMem(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
        }

        void Initialize() {
            // ── Special-cased builtins first (these override the generic type tables) ──
            // Add builtins
            Add(Keyword::K_LEN, BuiltinId::Len, BuiltinType::Long());
            Add(Keyword::K_LBOUND, BuiltinId::Lbound, BuiltinType::Long());
            Add(Keyword::K_UBOUND, BuiltinId::Ubound, BuiltinType::Long());
            Add(Keyword::K_SADD, BuiltinId::Sadd, BuiltinType::Long());
            Add(Keyword::K_VARPTR, BuiltinId::Varptr, BuiltinType::Long());
            Add(Keyword::K_VARSEG, BuiltinId::Varseg, BuiltinType::Long());
            Add(Keyword::K_INP, BuiltinId::Inp, BuiltinType::Integer());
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
            Add(Keyword::K_CINT, BuiltinId::CInt, BuiltinType::Integer());
            Add(Keyword::K_CLNG, BuiltinId::CLng, BuiltinType::Long());
            Add(Keyword::K_RND, BuiltinId::Rnd, BuiltinType::Single());
            Add(Keyword::K_CSNG, BuiltinId::CSng, BuiltinType::Single());
            Add(Keyword::K__PI, BuiltinId::Pi, BuiltinType::Double());
            AddLong(Keyword::K__TRUE, BuiltinId::True);
            AddLong(Keyword::K__FALSE, BuiltinId::False);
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
            Add(Keyword::K__SCREENSHOW, BuiltinId::ScreenShow, nullptr);
            Add(Keyword::K__SCREENHIDE, BuiltinId::ScreenHide, nullptr);
            Add(Keyword::K__MOUSEHIDE, BuiltinId::MouseHide, nullptr);
            Add(Keyword::K__MOUSESHOW, BuiltinId::MouseShow, nullptr);
            Add(Keyword::K__ICON, BuiltinId::Icon, nullptr);
            Add(Keyword::K__LIMIT, BuiltinId::Limit, nullptr);
            Add(Keyword::K__CONTROLCHR, BuiltinId::ControlChr, nullptr);
            Add(Keyword::K__BLINK, BuiltinId::Blink, nullptr);
            Add(Keyword::K__FONT, BuiltinId::Font, nullptr);
            Add(Keyword::K__PRINTSTRING, BuiltinId::PrintString, nullptr);
            Add(Keyword::K__MEMFREE, BuiltinId::MemFree, nullptr);
            Add(Keyword::K__MEMCOPY, BuiltinId::MemCopy, nullptr);
            Add(Keyword::K__MEMPUT, BuiltinId::MemPut, nullptr);
            Add(Keyword::K__MEMFILL, BuiltinId::MemFill, nullptr);
            Add(Keyword::K__MIDISOUNDBANK, BuiltinId::MidiSoundBank, nullptr);
            Add(Keyword::K_NAME, BuiltinId::Name, nullptr);
            Add(Keyword::K__TITLE, BuiltinId::Title, nullptr);
            Add(Keyword::K__PUTIMAGE, BuiltinId::PutImage, nullptr);
            Add(Keyword::K__CAST, BuiltinId::Cast, nullptr);
            // AddDouble builtins
            AddDouble(Keyword::K_CVD, BuiltinId::Cvd);
            AddDouble(Keyword::K_CVDMBF, BuiltinId::CvdMbf);
            AddDouble(Keyword::K_TIMER, BuiltinId::Timer);
            AddDouble(Keyword::K_VAL, BuiltinId::Val);
            // AddInteger builtins
            AddInteger(Keyword::K_CVI, BuiltinId::Cvi);
            AddInteger(Keyword::K_CVSMBF, BuiltinId::CvsMbf);
            // AddLong builtins
            AddLong(Keyword::K_CVL, BuiltinId::Cvl);
            AddLong(Keyword::K_SHELL, BuiltinId::Shell);
            AddLong(Keyword::K_FREEFILE, BuiltinId::FreeFile);
            AddLong(Keyword::K_ERR, BuiltinId::Err);
            AddLong(Keyword::K_ERL, BuiltinId::Erl);
            AddLong(Keyword::K__ERRORLINE, BuiltinId::ErrorLine);
            AddLong(Keyword::K__INCLERRORLINE, BuiltinId::InclErrorLine);
            AddLong(Keyword::K__WIDTH, BuiltinId::Width);
            AddLong(Keyword::K__HEIGHT, BuiltinId::Height);
            AddLong(Keyword::K__PIXELSIZE, BuiltinId::PixelSize);
            AddLong(Keyword::K_POINT, BuiltinId::Point);
            AddLong(Keyword::K_PEEK, BuiltinId::Peek);
            AddLong(Keyword::K_ASC, BuiltinId::Asc);
            AddLong(Keyword::K_INSTR, BuiltinId::Instr);
            AddLong(Keyword::K__RGB, BuiltinId::Rgb);
            AddLong(Keyword::K__RGBA, BuiltinId::Rgba);
            AddLong(Keyword::K__RGB32, BuiltinId::Rgb32);
            AddLong(Keyword::K__KEYDOWN, BuiltinId::KeyDown);
            AddLong(Keyword::K__MOUSEBUTTON, BuiltinId::MouseButton);
            AddLong(Keyword::K__MOUSEINPUT, BuiltinId::MouseInput);
            AddLong(Keyword::K__MOUSEWHEEL, BuiltinId::MouseWheel);
            AddLong(Keyword::K__RESIZE, BuiltinId::Resize);
            AddLong(Keyword::K__RESIZEWIDTH, BuiltinId::ResizeWidth);
            AddLong(Keyword::K__RESIZEHEIGHT, BuiltinId::ResizeHeight);
            AddLong(Keyword::K__RED32, BuiltinId::Red32);
            AddLong(Keyword::K__GREEN32, BuiltinId::Green32);
            AddLong(Keyword::K__BLUE32, BuiltinId::Blue32);
            AddLong(Keyword::K__ALPHA32, BuiltinId::Alpha32);
            AddLong(Keyword::K__HUE32, BuiltinId::Hue32);
            AddLong(Keyword::K__SATURATION32, BuiltinId::Saturation32);
            AddLong(Keyword::K__BRIGHTNESS32, BuiltinId::Brightness32);
            AddLong(Keyword::K__PALETTECOLOR, BuiltinId::PaletteColor);
            AddLong(Keyword::K__LOADIMAGE, BuiltinId::LoadImage);
            AddLong(Keyword::K__SNDOPEN, BuiltinId::SndOpen);
            AddLong(Keyword::K__FILEEXISTS, BuiltinId::FileExists);
            AddLong(Keyword::K__DIREXISTS, BuiltinId::DirExists);
            AddLong(Keyword::K__SCREENX, BuiltinId::ScreenX);
            AddLong(Keyword::K__SCREENY, BuiltinId::ScreenY);
            AddLong(Keyword::K__FONTWIDTH, BuiltinId::FontWidth);
            AddLong(Keyword::K__FONTHEIGHT, BuiltinId::FontHeight);
            AddLong(Keyword::K__SCREENEXISTS, BuiltinId::ScreenExists);
            AddLong(Keyword::K__SCREENICON, BuiltinId::ScreenIcon);
            AddLong(Keyword::K__DESKTOPWIDTH, BuiltinId::DesktopWidth);
            AddLong(Keyword::K__DESKTOPHEIGHT, BuiltinId::DesktopHeight);
            AddLong(Keyword::K__WINDOWHANDLE, BuiltinId::WindowHandle);
            AddLong(Keyword::K__WINDOWHASFOCUS, BuiltinId::WindowHasFocus);
            AddLong(Keyword::K__CONSOLE, BuiltinId::Console);
            AddLong(Keyword::K__MOUSEX, BuiltinId::MouseX);
            AddLong(Keyword::K__MOUSEY, BuiltinId::MouseY);
            AddLong(Keyword::K__COMMANDCOUNT, BuiltinId::CommandCount);
            AddLong(Keyword::K__DEVICES, BuiltinId::Devices);
            AddLong(Keyword::K__DEVICEINPUT, BuiltinId::DeviceInput);
            AddLong(Keyword::K__LASTAXIS, BuiltinId::LastAxis);
            AddLong(Keyword::K__LASTBUTTON, BuiltinId::LastButton);
            AddLong(Keyword::K__LASTWHEEL, BuiltinId::LastWheel);
            AddLong(Keyword::K__BUTTON, BuiltinId::Button);
            AddLong(Keyword::K__BUTTONCHANGE, BuiltinId::ButtonChange);
            AddLong(Keyword::K__WHEEL, BuiltinId::Wheel);
            AddLong(Keyword::K__KEYHIT, BuiltinId::KeyHit);
            AddLong(Keyword::K_SPC, BuiltinId::Spc);
            AddLong(Keyword::K_TAB, BuiltinId::Tab);
            // AddSingle builtins
            AddSingle(Keyword::K_CVS, BuiltinId::Cvs);
            AddSingle(Keyword::K_FRE, BuiltinId::Fre);
            AddSingle(Keyword::K_UBYTE, BuiltinId::Ubyte);
            AddSingle(Keyword::K__AXIS, BuiltinId::Axis);
            // AddString builtins
            AddString(Keyword::K_CHR_DOLLAR, BuiltinId::Chr);
            AddString(Keyword::K_LEFT_DOLLAR, BuiltinId::Left);
            AddString(Keyword::K_RIGHT_DOLLAR, BuiltinId::Right);
            AddString(Keyword::K_SPACE_DOLLAR, BuiltinId::Space);
            AddString(Keyword::K_STR_DOLLAR, BuiltinId::Str);
            AddString(Keyword::K_UCASE_DOLLAR, BuiltinId::UCase);
            AddString(Keyword::K_LCASE_DOLLAR, BuiltinId::LCase);
            AddString(Keyword::K__TRIM_DOLLAR, BuiltinId::Trim);
            AddString(Keyword::K_STRING_DOLLAR, BuiltinId::String);
            AddString(Keyword::K_HEX_DOLLAR, BuiltinId::Hex);
            AddString(Keyword::K__BIN_DOLLAR, BuiltinId::Bin);
            AddString(Keyword::K_INPUT_DOLLAR, BuiltinId::InputDollar);
            AddString(Keyword::K_LTRIM_DOLLAR, BuiltinId::LTrim);
            AddString(Keyword::K_RTRIM_DOLLAR, BuiltinId::RTrim);
            AddString(Keyword::K_COMMAND_DOLLAR, BuiltinId::Command);
            AddString(Keyword::K_ENVIRON_DOLLAR, BuiltinId::Environ);
            AddString(Keyword::K__READFILE_DOLLAR, BuiltinId::ReadFile);
            AddString(Keyword::K__FILES_DOLLAR, BuiltinId::Files);
            AddString(Keyword::K__INCLERRORFILE_DOLLAR, BuiltinId::InclErrorFile);
            AddString(Keyword::K__ERRORFILE_DOLLAR, BuiltinId::ErrorFile);
            AddString(Keyword::K__ERRORMESSAGE_DOLLAR, BuiltinId::ErrorMessage);
            AddString(Keyword::K__ERROR_DOLLAR, BuiltinId::ErrorDollar);
            AddString(Keyword::K_MKI_DOLLAR, BuiltinId::Mki);
            AddString(Keyword::K_MKL_DOLLAR, BuiltinId::Mkl);
            AddString(Keyword::K_MKS_DOLLAR, BuiltinId::Mks);
            AddString(Keyword::K_MKD_DOLLAR, BuiltinId::Mkd);
            AddString(Keyword::K_MKSMBF_DOLLAR, BuiltinId::MksMbf);
            AddString(Keyword::K_MKDMBF_DOLLAR, BuiltinId::MkdMbf);
            AddString(Keyword::K_OCT_DOLLAR, BuiltinId::Oct);
            AddString(Keyword::K_INKEY_DOLLAR, BuiltinId::Inkey);
            AddString(Keyword::K_DATE_DOLLAR, BuiltinId::Date);
            AddString(Keyword::K_TIME_DOLLAR, BuiltinId::Time);
            AddString(Keyword::K_CURDIR_DOLLAR, BuiltinId::CurDir);
            AddString(Keyword::K__STARTDIR_DOLLAR, BuiltinId::StartDir);
            AddString(Keyword::K__OS_DOLLAR, BuiltinId::OperatingSystem);
            AddString(Keyword::K__TITLE_DOLLAR, BuiltinId::TitleDollar);
            AddString(Keyword::K__DEVICE_DOLLAR, BuiltinId::Device);
            AddString(Keyword::K__INFLATE_DOLLAR, BuiltinId::Inflate);
            AddString(Keyword::K__DEFLATE_DOLLAR, BuiltinId::Deflate);
            AddString(Keyword::K__INPUTBOX_DOLLAR, BuiltinId::InputBox);
            AddString(Keyword::K__OPENFILEDIALOG_DOLLAR, BuiltinId::OpenFileDialog);
            AddString(Keyword::K__SAVEFILEDIALOG_DOLLAR, BuiltinId::SaveFileDialog);
            AddString(Keyword::K__TOSTR_DOLLAR, BuiltinId::ToStr);
            // AddUnsignedLong builtins
            AddUnsignedLong(Keyword::K__RGBA32, BuiltinId::Rgba32);
            AddUnsignedLong(Keyword::K__HSB32, BuiltinId::Hsb32);
            AddUnsignedLong(Keyword::K__HSBA32, BuiltinId::Hsba32);
        }
    };

} // namespace QBC
