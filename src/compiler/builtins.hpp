// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "type_system.hpp"

#include <memory>
#include <set>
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
        int32_t minArgs = 0;                 // minimum arguments required; 0 for variable-like builtins
        int32_t maxArgs = -1;                // maximum allowed arguments; -1 means unbounded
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

        [[nodiscard]] int32_t MinArgs(BuiltinId id) const {
            const BuiltinInfo *info = Lookup(id);
            return info ? info->minArgs : 0;
        }

        [[nodiscard]] int32_t MaxArgs(BuiltinId id) const {
            const BuiltinInfo *info = Lookup(id);
            return info ? info->maxArgs : -1;
        }

        // Returns true if `base` (without a type suffix) has a string builtin
        // counterpart (e.g. "CHR" -> "CHR$" or "_TRIM" -> "_TRIM$").
        [[nodiscard]] bool IsStringBuiltinBase(std::string_view base) const {
            std::string suffixed(base);
            suffixed.push_back('$');
            auto it = builtins_.find(suffixed);
            return it != builtins_.end() && it->second.returnType && it->second.returnType->IsString();
        }

        // Returns true if the builtin with `id` is a QBX statement-level builtin
        // whose return value may be discarded without requiring CALL.
        [[nodiscard]] bool IsStatementBuiltin(BuiltinId id) const {
            return statementBuiltins_.count(id) != 0;
        }

      private:
        std::unordered_map<std::string, BuiltinInfo, TransparentStringHash, std::equal_to<>> builtins_;
        std::vector<const BuiltinInfo *> byId_;
        std::set<BuiltinId> statementBuiltins_;

        Builtins() {
            Initialize();
            BuildById();
        }

        void BuildById() {
            uint32_t maxId = 0;
            for (const auto &[name, info] : builtins_) {
                (void)name;
                const auto id = static_cast<uint32_t>(info.id);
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

        void SetArgRange(BuiltinId id, int32_t min, int32_t max = -1) {
            for (auto &[name, info] : builtins_) {
                (void)name;
                if (info.id == id) {
                    info.minArgs = min;
                    info.maxArgs = max;
                    return;
                }
            }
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

        void AddByte(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Byte());
        }

        void AddOffset(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::Offset());
        }

        void AddMem(std::string_view upper, BuiltinId id) {
            Add(upper, id, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
        }

        void Initialize() {
            // ── Special-cased builtins first (these override the generic type tables) ──
            // Add builtins
            Add(Keyword::K_LEN, BuiltinId::Len, BuiltinType::Long());
            Add(Keyword::K__SHELLHIDE, BuiltinId::ShellHide, BuiltinType::Long());
            Add(Keyword::K__SMOOTH, BuiltinId::Smooth, BuiltinType::Long());
            Add(Keyword::K_LBOUND, BuiltinId::Lbound, BuiltinType::Long());
            Add(Keyword::K_UBOUND, BuiltinId::Ubound, BuiltinType::Long());
            Add(Keyword::K_SADD, BuiltinId::Sadd, BuiltinType::Offset());
            Add(Keyword::K_VARPTR, BuiltinId::Varptr, BuiltinType::Offset());
            AddString(Keyword::K_VARPTR_DOLLAR, BuiltinId::VarptrDollar);
            Add(Keyword::K_WAIT, BuiltinId::Wait, nullptr);
            Add(Keyword::K_VARSEG, BuiltinId::Varseg, BuiltinType::Offset());
            Add(Keyword::K_INP, BuiltinId::Inp, BuiltinType::Integer());
            Add(Keyword::K__OFFSET, BuiltinId::Offset, BuiltinType::UnsignedInt64());
            Add(Keyword::K__MEM, BuiltinId::Mem, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__MEMELEMENT, BuiltinId::MemElement, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            AddLong(Keyword::K__MEMEXISTS, BuiltinId::MemExists);
            Add(Keyword::K__MEMIMAGE, BuiltinId::MemImage, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__MEMNEW, BuiltinId::MemNew, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__MEMGET, BuiltinId::MemGet, nullptr);
            Add(Keyword::K__EMBEDDED_DOLLAR, BuiltinId::Embedded, BuiltinType::String());
            Add(Keyword::K_EOF, BuiltinId::Eof, BuiltinType::Integer());
            Add(Keyword::K_LOF, BuiltinId::Lof, BuiltinType::Integer64());
            Add(Keyword::K_LOC, BuiltinId::Loc, BuiltinType::Integer64());
            Add(Keyword::K_SEEK, BuiltinId::Seek, BuiltinType::Integer64());
            Add(Keyword::K_IOCTL, BuiltinId::Ioctl, nullptr);
            Add(Keyword::K_IOCTL_DOLLAR, BuiltinId::IoctlDollar, BuiltinType::String());
            Add(Keyword::K_FILEATTR, BuiltinId::FileAttr, BuiltinType::Integer64());
            Add(Keyword::K_LINE, BuiltinId::Line, BuiltinType::Integer());
            Add(Keyword::K__NEWIMAGE, BuiltinId::NewImage, BuiltinType::Long());
            Add(Keyword::K__COPYIMAGE, BuiltinId::CopyImage, BuiltinType::Long());
            Add(Keyword::K__DEST, BuiltinId::Dest, BuiltinType::Long());
            Add(Keyword::K__SOURCE, BuiltinId::Source, BuiltinType::Long());

            Add(Keyword::K__SAVEIMAGE, BuiltinId::SaveImage, nullptr);
            Add(Keyword::K__FREETIMER, BuiltinId::FreeTimer, BuiltinType::Long());
            Add(Keyword::K__FREEFONT, BuiltinId::FreeFont, nullptr);
            Add(Keyword::K__DELAY, BuiltinId::Delay, nullptr);
            Add(Keyword::K_SLEEP, BuiltinId::Sleep, nullptr);
            Add(Keyword::K__DEPTHBUFFER, BuiltinId::DepthBuffer, nullptr);
            Add(Keyword::K_SIGNAL, BuiltinId::Signal, nullptr);
            Add(Keyword::K_UEVENT, BuiltinId::UEvent, nullptr);
            Add(Keyword::K_SETUEVENT, BuiltinId::SetUEvent, nullptr);
            Add(Keyword::K_SCREEN, BuiltinId::Screen, BuiltinType::Long());
            Add(Keyword::K__OPENHOST, BuiltinId::OpenHost, BuiltinType::Long());
            Add(Keyword::K__OPENCLIENT, BuiltinId::OpenClient, BuiltinType::Long());
            Add(Keyword::K__OPENCONNECTION, BuiltinId::OpenConnection, BuiltinType::Long());
            Add(Keyword::K__CONNECTED, BuiltinId::Connected, BuiltinType::Long());
            Add(Keyword::K__CONNECTIONADDRESS, BuiltinId::ConnectionAddress, BuiltinType::String());
            Add(Keyword::K__CONNECTIONADDRESS_DOLLAR, BuiltinId::ConnectionAddress, BuiltinType::String());
            Add(Keyword::K__STATUSCODE, BuiltinId::StatusCode, BuiltinType::Long());
            Add(Keyword::K__ENCODEURL_DOLLAR, BuiltinId::EncodeURL, BuiltinType::String());
            Add(Keyword::K__DECODEURL_DOLLAR, BuiltinId::DecodeURL, BuiltinType::String());
            Add(Keyword::K__IIF, BuiltinId::Iif, nullptr);
            Add(Keyword::K__ROL, BuiltinId::Rol, nullptr);
            Add(Keyword::K__ROR, BuiltinId::Ror, nullptr);
            Add(Keyword::K__SHL, BuiltinId::Shl, nullptr);
            Add(Keyword::K__SHR, BuiltinId::Shr, nullptr);
            Add(Keyword::K_MID_DOLLAR, BuiltinId::Mid, BuiltinType::String());
            Add(Keyword::K__ACCEPTFILEDROP, BuiltinId::AcceptFileDrop, nullptr);
            Add(Keyword::K__FINISHDROP, BuiltinId::FinishDrop, nullptr);
            Add(Keyword::K__ALLOWFULLSCREEN, BuiltinId::AllowFullscreen, nullptr);
            Add(Keyword::K__FULLSCREEN, BuiltinId::Fullscreen, BuiltinType::Long());
            Add(Keyword::K__AUTODISPLAY, BuiltinId::AutoDisplay, BuiltinType::Long());
            Add(Keyword::K__DISPLAY, BuiltinId::Display, BuiltinType::Long());
            Add(Keyword::K__DISPLAYORDER, BuiltinId::DisplayOrder, nullptr);
            Add(Keyword::K__GLRENDER, BuiltinId::GlRender, nullptr);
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
            Add(Keyword::K__HYPOT, BuiltinId::Hypot, BuiltinType::Double());
            Add(Keyword::K_CINT, BuiltinId::CInt, BuiltinType::Integer());
            Add(Keyword::K_CLNG, BuiltinId::CLng, BuiltinType::Long());
            Add(Keyword::K_RANDOMIZE, BuiltinId::Randomize, nullptr);
            Add(Keyword::K__PRINTIMAGE, BuiltinId::PrintImage, nullptr);
            Add(Keyword::K_RND, BuiltinId::Rnd, BuiltinType::Single());
            Add(Keyword::K_CSNG, BuiltinId::CSng, BuiltinType::Single());
            Add(Keyword::K__PI, BuiltinId::Pi, BuiltinType::Double());
            Add(Keyword::K__ACOS, BuiltinId::ACos, BuiltinType::Double());
            Add(Keyword::K__ACOSH, BuiltinId::ACosh, BuiltinType::Double());
            Add(Keyword::K__ASIN, BuiltinId::ASin, BuiltinType::Double());
            Add(Keyword::K__ARCSEC, BuiltinId::ArcSec, BuiltinType::Double());
            Add(Keyword::K__ARCCOT, BuiltinId::ArcCot, BuiltinType::Double());
            Add(Keyword::K__ARCCSC, BuiltinId::ArcCsc, BuiltinType::Double());
            Add(Keyword::K__SECH, BuiltinId::Sech, BuiltinType::Double());
            Add(Keyword::K__SETALPHA, BuiltinId::SetAlpha, nullptr);
            Add(Keyword::K__SINH, BuiltinId::Sinh, BuiltinType::Double());
            Add(Keyword::K__TANH, BuiltinId::Tanh, BuiltinType::Double());
            Add(Keyword::K__CSCH, BuiltinId::Csch, BuiltinType::Double());
            Add(Keyword::K__COTH, BuiltinId::Coth, BuiltinType::Double());
            Add(Keyword::K__COSH, BuiltinId::Cosh, BuiltinType::Double());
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
            Add(Keyword::K__CLAMP, BuiltinId::Clamp, BuiltinType::Double());
            Add(Keyword::K__MAX, BuiltinId::Max, BuiltinType::Double());
            Add(Keyword::K__MIN, BuiltinId::Min, BuiltinType::Double());
            Add(Keyword::K__SCREENSHOW, BuiltinId::ScreenShow, nullptr);
            Add(Keyword::K__SCREENHIDE, BuiltinId::ScreenHide, nullptr);
            Add(Keyword::K__SCREENCLICK, BuiltinId::ScreenClick, nullptr);
            Add(Keyword::K__MOUSECURSOR, BuiltinId::MouseCursor, nullptr);
            Add(Keyword::K__MOUSEHIDE, BuiltinId::MouseHide, nullptr);
            Add(Keyword::K__MOUSESHOW, BuiltinId::MouseShow, nullptr);
            Add(Keyword::K__MOUSEMOVE, BuiltinId::MouseMove, nullptr);
            Add(Keyword::K__ICON, BuiltinId::Icon, nullptr);
            Add(Keyword::K__KEYCLEAR, BuiltinId::KeyClear, nullptr);
            Add(Keyword::K__LOGERROR, BuiltinId::LogError, nullptr);
            Add(Keyword::K__LOGINFO, BuiltinId::LogInfo, nullptr);
            Add(Keyword::K__LOGMINLEVEL, BuiltinId::LogMinLevel, BuiltinType::Long());
            Add(Keyword::K__LOGTRACE, BuiltinId::LogTrace, nullptr);
            Add(Keyword::K__LOGWARN, BuiltinId::LogWarn, nullptr);
            Add(Keyword::K__LIMIT, BuiltinId::Limit, nullptr);
            Add(Keyword::K__WINDOWSIZELIMIT, BuiltinId::WindowSizeLimit, nullptr);
            Add(Keyword::K__MAPTRIANGLE, BuiltinId::MapTriangle, nullptr);
            AddLong(Keyword::K__MAPUNICODE, BuiltinId::MapUnicode);
            AddLong(Keyword::K__CONTROLCHR, BuiltinId::ControlChr);
            AddLong(Keyword::K__BLEND, BuiltinId::Blend);
            Add(Keyword::K__DONTBLEND, BuiltinId::DontBlend, nullptr);
            AddLong(Keyword::K__BLINK, BuiltinId::Blink);
            Add(Keyword::K_BEEP, BuiltinId::Beep, nullptr);
            Add(Keyword::K_CLS, BuiltinId::Cls, nullptr);
            Add(Keyword::K__NOTIFYPOPUP, BuiltinId::NotifyPopup, nullptr);
            AddLong(Keyword::K__MESSAGEBOX, BuiltinId::MessageBox);
            AddLong(Keyword::K__FONT, BuiltinId::Font);
            Add(Keyword::K__PRINTSTRING, BuiltinId::PrintString, nullptr);
            Add(Keyword::K__UPRINTSTRING, BuiltinId::UPrintString, nullptr);
            Add(Keyword::K__MEMFREE, BuiltinId::MemFree, nullptr);
            Add(Keyword::K__MEMCOPY, BuiltinId::MemCopy, nullptr);
            Add(Keyword::K__MEMPUT, BuiltinId::MemPut, nullptr);
            Add(Keyword::K_BLOAD, BuiltinId::Bload, nullptr);
            Add(Keyword::K_BSAVE, BuiltinId::Bsave, nullptr);
            Add(Keyword::K_ABSOLUTE, BuiltinId::Absolute, nullptr);
            Add(Keyword::K_CHAIN, BuiltinId::Chain, nullptr);
            Add(Keyword::K_CLEAR, BuiltinId::Clear, nullptr);
            Add(Keyword::K_RESET, BuiltinId::Reset, nullptr);
            Add(Keyword::K_FILES, BuiltinId::FilesStmt, nullptr);
            AddLong(Keyword::K_CSRLIN, BuiltinId::Csrlin);
            AddLong(Keyword::K_POS, BuiltinId::Pos);
            AddLong(Keyword::K_PEN, BuiltinId::Pen);
            Add(Keyword::K__MEMFILL, BuiltinId::MemFill, nullptr);
            Add(Keyword::K__MIDISOUNDBANK, BuiltinId::MidiSoundBank, nullptr);
            Add(Keyword::K_NAME, BuiltinId::Name, nullptr);
            Add(Keyword::K__TITLE, BuiltinId::Title, nullptr);
            Add(Keyword::K__PUTIMAGE, BuiltinId::PutImage, nullptr);
            Add(Keyword::K__CAST, BuiltinId::Cast, nullptr);
            Add(Keyword::K__CV, BuiltinId::Cv, BuiltinType::Double());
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
            AddLong(Keyword::K_LPOS, BuiltinId::Lpos);
            AddInteger64(Keyword::K__FREEIMAGE, BuiltinId::FreeImage);

            AddLong(Keyword::K_FREEFILE, BuiltinId::FreeFile);
            AddLong(Keyword::K_ERR, BuiltinId::Err);
            AddLong(Keyword::K_ERL, BuiltinId::Erl);
            AddLong(Keyword::K__ERRORLINE, BuiltinId::ErrorLine);
            AddLong(Keyword::K__INCLERRORLINE, BuiltinId::InclErrorLine);
            AddLong(Keyword::K__WIDTH, BuiltinId::Width);
            AddLong(Keyword::K__HEIGHT, BuiltinId::Height);
            AddLong(Keyword::K__PIXELSIZE, BuiltinId::PixelSize);
            AddLong(Keyword::K_POINT, BuiltinId::Point);
            AddSingle(Keyword::K_PMAP, BuiltinId::PMap);
            AddInteger(Keyword::K_PEEK, BuiltinId::Peek);
            Add(Keyword::K_POKE, BuiltinId::Poke, nullptr);
            Add(Keyword::K_RUN, BuiltinId::Run, nullptr);
            AddLong(Keyword::K_STICK, BuiltinId::Stick);
            AddLong(Keyword::K_STRIG, BuiltinId::Strig);
            AddLong(Keyword::K__KEEPBACKGROUND, BuiltinId::KeepBackground);
            AddLong(Keyword::K__ONLYBACKGROUND, BuiltinId::OnlyBackground);
            AddLong(Keyword::K__FILLBACKGROUND, BuiltinId::FillBackground);
            AddLong(Keyword::K__PRINTMODE, BuiltinId::PrintMode);
            AddLong(Keyword::K_ASC, BuiltinId::Asc);
            AddLong(Keyword::K_INSTR, BuiltinId::Instr);
            AddLong(Keyword::K__INSTRREV, BuiltinId::InstrRev);
            AddLong(Keyword::K__RGB, BuiltinId::Rgb);
            AddLong(Keyword::K__RGBA, BuiltinId::Rgba);
            AddLong(Keyword::K__RGB32, BuiltinId::Rgb32);
            AddLong(Keyword::K__KEYDOWN, BuiltinId::KeyDown);
            AddLong(Keyword::K__MOUSEBUTTON, BuiltinId::MouseButton);
            AddByte(Keyword::K__MOUSEDISABLED, BuiltinId::MouseDisabled);
            AddLong(Keyword::K__MOUSEHIDDEN, BuiltinId::MouseHidden);
            AddLong(Keyword::K__MOUSEINPUT, BuiltinId::MouseInput);
            AddDouble(Keyword::K__MOUSEMOVEMENTX, BuiltinId::MouseMovementX);
            AddDouble(Keyword::K__MOUSEMOVEMENTY, BuiltinId::MouseMovementY);
            AddDouble(Keyword::K__MOUSEWHEEL, BuiltinId::MouseWheel);
            AddLong(Keyword::K__RESIZE, BuiltinId::Resize);
            AddLong(Keyword::K__RESIZEWIDTH, BuiltinId::ResizeWidth);
            AddLong(Keyword::K__READBIT, BuiltinId::ReadBit);
            AddLong(Keyword::K__RESETBIT, BuiltinId::ResetBit);
            AddLong(Keyword::K__SETBIT, BuiltinId::SetBit);
            AddLong(Keyword::K__TOGGLEBIT, BuiltinId::ToggleBit);
            AddLong(Keyword::K__RESIZEHEIGHT, BuiltinId::ResizeHeight);
            AddLong(Keyword::K__RED32, BuiltinId::Red32);
            AddLong(Keyword::K__GREEN32, BuiltinId::Green32);
            AddLong(Keyword::K__BLUE32, BuiltinId::Blue32);
            AddLong(Keyword::K__ALPHA32, BuiltinId::Alpha32);
            AddLong(Keyword::K__HUE32, BuiltinId::Hue32);
            AddLong(Keyword::K__SATURATION32, BuiltinId::Saturation32);
            AddLong(Keyword::K__BRIGHTNESS32, BuiltinId::Brightness32);
            AddLong(Keyword::K__PALETTECOLOR, BuiltinId::PaletteColor);
            AddLong(Keyword::K__CLEARCOLOR, BuiltinId::ClearColor);
            AddLong(Keyword::K__DEFAULTCOLOR, BuiltinId::DefaultColor);
            Add(Keyword::K__COPYPALETTE, BuiltinId::CopyPalette, nullptr);
            AddLong(Keyword::K__NONE, BuiltinId::NoneValue);
            AddLong(Keyword::K__LOADIMAGE, BuiltinId::LoadImage);
            AddLong(Keyword::K__LOADFONT, BuiltinId::LoadFont);
            AddLong(Keyword::K__SNDOPEN, BuiltinId::SndOpen);
            AddLong(Keyword::K__SNDCOPY, BuiltinId::SndCopy);
            AddDouble(Keyword::K__SNDLEN, BuiltinId::SndLen);
            AddDouble(Keyword::K__SNDGETPOS, BuiltinId::SndGetPos);
            AddLong(Keyword::K__SNDNEW, BuiltinId::SndNew);
            AddLong(Keyword::K__SNDOPENRAW, BuiltinId::SndOpenRaw);
            AddLong(Keyword::K__SNDPLAYING, BuiltinId::SndPlaying);
            AddLong(Keyword::K__SNDPAUSED, BuiltinId::SndPaused);
            AddLong(Keyword::K__SNDRATE, BuiltinId::SndRate);
            AddDouble(Keyword::K__SNDRAWLEN, BuiltinId::SndRawLen);
            Add(Keyword::K__MEMSOUND, BuiltinId::MemSound, BuiltinType::MakeBuiltin(TypeRef::Kind::Mem));
            Add(Keyword::K__SNDCLOSE, BuiltinId::SndClose, nullptr);
            Add(Keyword::K__SNDPLAY, BuiltinId::SndPlay, nullptr);
            Add(Keyword::K__SNDLOOP, BuiltinId::SndLoop, nullptr);
            Add(Keyword::K__SNDSTOP, BuiltinId::SndStop, nullptr);
            Add(Keyword::K__SNDPAUSE, BuiltinId::SndPause, nullptr);
            Add(Keyword::K__SNDSETPOS, BuiltinId::SndSetPos, nullptr);
            Add(Keyword::K__SNDLIMIT, BuiltinId::SndLimit, nullptr);
            Add(Keyword::K__SNDVOL, BuiltinId::SndVol, nullptr);
            Add(Keyword::K__SNDBAL, BuiltinId::SndBal, nullptr);
            Add(Keyword::K__SNDPLAYCOPY, BuiltinId::SndPlayCopy, nullptr);
            Add(Keyword::K__SNDPLAYFILE, BuiltinId::SndPlayFile, nullptr);
            Add(Keyword::K__SNDRAW, BuiltinId::SndRaw, nullptr);
            Add(Keyword::K__SNDRAWBATCH, BuiltinId::SndRawBatch, nullptr);
            Add(Keyword::K__SNDRAWDONE, BuiltinId::SndRawDone, nullptr);
            Add(Keyword::K_SOUND, BuiltinId::Sound, nullptr);
            AddDouble(Keyword::K_PLAY, BuiltinId::Play);
            Add(Keyword::K__WAVE, BuiltinId::Wave, nullptr);
            AddLong(Keyword::K__FILEEXISTS, BuiltinId::FileExists);
            AddLong(Keyword::K__DIREXISTS, BuiltinId::DirExists);
            AddLong(Keyword::K__ENVIRONCOUNT, BuiltinId::EnvironCount);
            AddLong(Keyword::K__SCREENX, BuiltinId::ScreenX);
            AddLong(Keyword::K__SCREENY, BuiltinId::ScreenY);
            AddLong(Keyword::K__SCREENIMAGE, BuiltinId::ScreenImage);
            Add(Keyword::K__SCREENMOVE, BuiltinId::ScreenMove, nullptr);
            Add(Keyword::K__SCREENPRINT, BuiltinId::ScreenPrint, nullptr);
            AddLong(Keyword::K__MIDDLE, BuiltinId::Middle);
            AddLong(Keyword::K__FONTWIDTH, BuiltinId::FontWidth);
            AddLong(Keyword::K__FONTHEIGHT, BuiltinId::FontHeight);
            AddLong(Keyword::K__UFONTHEIGHT, BuiltinId::UFontHeight);
            AddLong(Keyword::K__ULINESPACING, BuiltinId::ULineSpacing);
            AddLong(Keyword::K__PRINTWIDTH, BuiltinId::PrintWidth);
            AddLong(Keyword::K__UPRINTWIDTH, BuiltinId::UPrintWidth);
            AddLong(Keyword::K__UCHARPOS, BuiltinId::UCharPos);
            AddLong(Keyword::K__SCREENEXISTS, BuiltinId::ScreenExists);
            AddLong(Keyword::K__SCREENICON, BuiltinId::ScreenIcon);
            AddLong(Keyword::K__DESKTOPWIDTH, BuiltinId::DesktopWidth);
            AddLong(Keyword::K__DESKTOPHEIGHT, BuiltinId::DesktopHeight);
            AddLong(Keyword::K__DESKTOPREFRESHRATE, BuiltinId::DesktopRefreshRate);
            AddOffset(Keyword::K__WINDOWHANDLE, BuiltinId::WindowHandle);
            AddLong(Keyword::K__WINDOWHASFOCUS, BuiltinId::WindowHasFocus);
            AddLong(Keyword::K__CONSOLE, BuiltinId::Console);
            Add(Keyword::K__CONSOLECURSOR, BuiltinId::ConsoleCursor, nullptr);
            Add(Keyword::K__CONSOLEFONT, BuiltinId::ConsoleFont, nullptr);
            AddLong(Keyword::K__CONSOLEINPUT, BuiltinId::ConsoleInput);
            Add(Keyword::K__CONSOLETITLE, BuiltinId::ConsoleTitle, nullptr);
            Add(Keyword::K__CONTINUE, BuiltinId::Continue, nullptr);
            AddLong(Keyword::K__CINP, BuiltinId::Cinp);
            AddLong(Keyword::K__CLIPBOARDIMAGE, BuiltinId::ClipboardImage);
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
            AddLong(Keyword::K__CAPSLOCK, BuiltinId::CapsLock);
            AddLong(Keyword::K__NUMLOCK, BuiltinId::NumLock);
            AddLong(Keyword::K__SCROLLLOCK, BuiltinId::ScrollLock);
            AddLong(Keyword::K_SPC, BuiltinId::Spc);
            AddLong(Keyword::K_TAB, BuiltinId::Tab);
            // AddSingle builtins
            AddSingle(Keyword::K_CVS, BuiltinId::Cvs);
            AddSingle(Keyword::K_FRE, BuiltinId::Fre);
            AddDouble(Keyword::K__AXIS, BuiltinId::Axis);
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
            AddString(Keyword::K__COMPILEDATE_DOLLAR, BuiltinId::CompileDate);
            AddString(Keyword::K__COMPILERVERSION_DOLLAR, BuiltinId::CompilerVersion);
            AddString(Keyword::K__COMPILETIME_DOLLAR, BuiltinId::CompileTime);
            AddString(Keyword::K_ENVIRON_DOLLAR, BuiltinId::Environ);
            AddString(Keyword::K__READFILE_DOLLAR, BuiltinId::ReadFile);
            Add(Keyword::K__WRITEFILE, BuiltinId::WriteFile, nullptr);
            AddString(Keyword::K__FILES_DOLLAR, BuiltinId::Files);
            AddString(Keyword::K__DROPPEDFILE_DOLLAR, BuiltinId::DroppedFile);
            AddLong(Keyword::K__TOTALDROPPEDFILES, BuiltinId::TotalDroppedFiles);
            AddString(Keyword::K__INCLERRORFILE_DOLLAR, BuiltinId::InclErrorFile);
            AddString(Keyword::K__ERRORFILE_DOLLAR, BuiltinId::ErrorFile);
            AddString(Keyword::K__ERRORMESSAGE_DOLLAR, BuiltinId::ErrorMessage);
            AddLong(Keyword::K__EXIT, BuiltinId::Exit);
            AddString(Keyword::K_MKI_DOLLAR, BuiltinId::Mki);
            AddString(Keyword::K_MKL_DOLLAR, BuiltinId::Mkl);
            AddString(Keyword::K_MKS_DOLLAR, BuiltinId::Mks);
            AddString(Keyword::K_MKD_DOLLAR, BuiltinId::Mkd);
            AddString(Keyword::K_MKSMBF_DOLLAR, BuiltinId::MksMbf);
            AddString(Keyword::K_MKDMBF_DOLLAR, BuiltinId::MkdMbf);
            AddString(Keyword::K__MK_DOLLAR, BuiltinId::MkString);
            AddString(Keyword::K_OCT_DOLLAR, BuiltinId::Oct);
            AddString(Keyword::K_INKEY_DOLLAR, BuiltinId::Inkey);
            AddString(Keyword::K__CLIPBOARD_DOLLAR, BuiltinId::Clipboard);
            AddString(Keyword::K_DATE_DOLLAR, BuiltinId::Date);
            AddString(Keyword::K_TIME_DOLLAR, BuiltinId::Time);
            AddString(Keyword::K__CWD_DOLLAR, BuiltinId::Cwd);
            AddString(Keyword::K__DIR_DOLLAR, BuiltinId::Dir);
            AddString(Keyword::K__FULLPATH_DOLLAR, BuiltinId::FullPath);
            AddString(Keyword::K__STARTDIR_DOLLAR, BuiltinId::StartDir);
            Add(Keyword::K__STRCMP, BuiltinId::StrCmp, BuiltinType::Long());
            Add(Keyword::K__STRICMP, BuiltinId::StrICmp, BuiltinType::Long());
            AddString(Keyword::K__OS_DOLLAR, BuiltinId::OperatingSystem);
            AddString(Keyword::K__TITLE_DOLLAR, BuiltinId::TitleDollar);
            AddString(Keyword::K__DEVICE_DOLLAR, BuiltinId::Device);
            AddString(Keyword::K__INFLATE_DOLLAR, BuiltinId::Inflate);
            AddString(Keyword::K__DEFLATE_DOLLAR, BuiltinId::Deflate);
            AddString(Keyword::K__INPUTBOX_DOLLAR, BuiltinId::InputBox);
            AddString(Keyword::K__OPENFILEDIALOG_DOLLAR, BuiltinId::OpenFileDialog);
            AddString(Keyword::K__SAVEFILEDIALOG_DOLLAR, BuiltinId::SaveFileDialog);
            AddString(Keyword::K__SELECTFOLDERDIALOG_DOLLAR, BuiltinId::SelectFolderDialog);
            AddString(Keyword::K__TOSTR_DOLLAR, BuiltinId::ToStr);
            AddDouble(Keyword::K__UPTIME, BuiltinId::Uptime);
            // AddUnsignedLong builtins
            AddUnsignedLong(Keyword::K__RGBA32, BuiltinId::Rgba32);
            AddUnsignedLong(Keyword::K__HSB32, BuiltinId::Hsb32);
            AddUnsignedLong(Keyword::K__HSBA32, BuiltinId::Hsba32);
            AddUnsignedLong(Keyword::K__COLORCHOOSERDIALOG, BuiltinId::ColorChooserDialog);

            // OpenGL and GLU immediate-mode commands and functions.
#define QBC_GL_BUILTIN(id, name, cpp, min, max, ...)                                                                                                           \
    Add(name, BuiltinId::id, nullptr);                                                                                                                         \
    SetArgRange(BuiltinId::id, min, max);
#define QBC_GL_FUNCTION(id, name, cpp, typeRef, min, max, ...)                                                                                                 \
    Add(name, BuiltinId::id, typeRef);                                                                                                                         \
    SetArgRange(BuiltinId::id, min, max);
#include "gl_builtins.inc"
#undef QBC_GL_BUILTIN
#undef QBC_GL_FUNCTION

            Add("_GLGETSTRING$", BuiltinId::GlGetString, BuiltinType::String());
            SetArgRange(BuiltinId::GlGetString, 1, 1);
            Add("_GLUERRORSTRING$", BuiltinId::GluErrorString, BuiltinType::String());
            SetArgRange(BuiltinId::GluErrorString, 1, 1);
            Add("_GLUGETSTRING$", BuiltinId::GluGetString, BuiltinType::String());
            SetArgRange(BuiltinId::GluGetString, 1, 1);

            SetBuiltinArgRanges();
            RegisterStatementBuiltins();
        }

        void RegisterStatementBuiltins() {
            // Graphics / window state builtins that are valid as statements.
            statementBuiltins_.insert({
                BuiltinId::AcceptFileDrop,
                BuiltinId::AllowFullscreen,
                BuiltinId::Fullscreen,
                BuiltinId::AutoDisplay,
                BuiltinId::Beep,
                BuiltinId::Cls,
                BuiltinId::Blend,
                BuiltinId::Blink,
                BuiltinId::Console,
                BuiltinId::ConsoleCursor,
                BuiltinId::ConsoleFont,
                BuiltinId::ConsoleTitle,
                BuiltinId::Continue,
                BuiltinId::ControlChr,
                BuiltinId::Delay,
                BuiltinId::Sleep,
                BuiltinId::DepthBuffer,
                BuiltinId::DontBlend,
                BuiltinId::Dest,
                BuiltinId::Display,
                BuiltinId::DisplayOrder,
                BuiltinId::Font,
                BuiltinId::FreeImage,
                BuiltinId::FreeFont,
                BuiltinId::FinishDrop,
                BuiltinId::GlRender,
                BuiltinId::Icon,
                BuiltinId::KeyClear,
                BuiltinId::LogError,
                BuiltinId::LogInfo,
                BuiltinId::LogMinLevel,
                BuiltinId::LogTrace,
                BuiltinId::LogWarn,
                BuiltinId::Limit,
                BuiltinId::MapTriangle,
                BuiltinId::MapUnicode,
                BuiltinId::Resize,
                BuiltinId::MemCopy,
                BuiltinId::MemFill,
                BuiltinId::MemFree,
                BuiltinId::MemGet,
                BuiltinId::MemPut,
                BuiltinId::Bload,
                BuiltinId::Bsave,
                BuiltinId::Absolute,
                BuiltinId::Chain,
                BuiltinId::Clear,
                BuiltinId::MessageBox,
                BuiltinId::MidiSoundBank,
                BuiltinId::MouseCursor,
                BuiltinId::MouseHide,
                BuiltinId::MouseShow,
                BuiltinId::MouseMove,
                BuiltinId::NotifyPopup,
                BuiltinId::SndBal,
                BuiltinId::SndClose,
                BuiltinId::SndLimit,
                BuiltinId::SndLoop,
                BuiltinId::SndPause,
                BuiltinId::SndPlay,
                BuiltinId::SndPlayCopy,
                BuiltinId::SndPlayFile,
                BuiltinId::SndRaw,
                BuiltinId::SndRawBatch,
                BuiltinId::SndRawDone,
                BuiltinId::SndSetPos,
                BuiltinId::SndStop,
                BuiltinId::SndVol,
                BuiltinId::Sound,
                BuiltinId::SoundWait,
                BuiltinId::SoundResume,
                BuiltinId::Play,
                BuiltinId::Wave,
                BuiltinId::ScreenMove,
                BuiltinId::ScreenPrint,
                BuiltinId::SetAlpha,
                BuiltinId::Name,
                BuiltinId::CapsLock,
                BuiltinId::NumLock,
                BuiltinId::ScrollLock,
                BuiltinId::PaletteColor,
                BuiltinId::ClearColor,
                BuiltinId::WindowSizeLimit,
                BuiltinId::CopyPalette,
                BuiltinId::PrintImage,
                BuiltinId::PrintMode,
                BuiltinId::PrintString,
                BuiltinId::UPrintString,
                BuiltinId::Randomize,
                BuiltinId::Poke,
                BuiltinId::Run,
                BuiltinId::Wait,
                BuiltinId::PutImage,
                BuiltinId::Screen,
                BuiltinId::SaveImage,
                BuiltinId::Reset,
                BuiltinId::FilesStmt,
                BuiltinId::Pen,
                BuiltinId::Strig,
                BuiltinId::ScreenHide,
                BuiltinId::ScreenShow,
                BuiltinId::ScreenIcon,
                BuiltinId::ScreenClick,
                BuiltinId::Shell,
                BuiltinId::ShellHide,
                BuiltinId::Source,
                BuiltinId::Title,
                BuiltinId::WriteFile,
                BuiltinId::Seek,
                BuiltinId::Ioctl,
                BuiltinId::Signal,
                BuiltinId::UEvent,
                BuiltinId::SetUEvent,
            });

            // OpenGL and GLU immediate-mode commands that are statements.
#define QBC_GL_BUILTIN(id, ...) statementBuiltins_.insert(BuiltinId::id);
#define QBC_GL_FUNCTION(...)
#include "gl_builtins.inc"
#undef QBC_GL_BUILTIN
#undef QBC_GL_FUNCTION
        }

        void SetBuiltinArgRanges() {
            // Most builtins are variable-like and accept zero arguments by default.
            // The list below marks builtins that are functions requiring arguments.
            // String functions
            SetArgRange(BuiltinId::Chr, 1, 1);
            SetArgRange(BuiltinId::Left, 2, 2);
            SetArgRange(BuiltinId::Right, 2, 2);
            SetArgRange(BuiltinId::Mid, 2, 3);
            SetArgRange(BuiltinId::Asc, 1, 2);
            SetArgRange(BuiltinId::LTrim, 1, 1);
            SetArgRange(BuiltinId::RTrim, 1, 1);
            SetArgRange(BuiltinId::Trim, 1, 1);
            SetArgRange(BuiltinId::UCase, 1, 1);
            SetArgRange(BuiltinId::LCase, 1, 1);
            SetArgRange(BuiltinId::Space, 1, 1);
            SetArgRange(BuiltinId::String, 2, 2);
            SetArgRange(BuiltinId::Str, 1, 1);
            SetArgRange(BuiltinId::Hex, 1, 1);
            SetArgRange(BuiltinId::Oct, 1, 1);
            SetArgRange(BuiltinId::Bin, 1, 1);
            SetArgRange(BuiltinId::Val, 1, 2);
            SetArgRange(BuiltinId::Instr, 2, 3);
            SetArgRange(BuiltinId::InstrRev, 2, 3);
            SetArgRange(BuiltinId::Environ, 1, 1);
            SetArgRange(BuiltinId::InputDollar, 1, 2);
            SetArgRange(BuiltinId::ToStr, 1, 2);
            SetArgRange(BuiltinId::ReadFile, 1, 1);
            SetArgRange(BuiltinId::WriteFile, 2, 2);
            SetArgRange(BuiltinId::Files, 0, 1);
            SetArgRange(BuiltinId::FilesStmt, 0, 1);
            SetArgRange(BuiltinId::Reset, 0, 0);
            SetArgRange(BuiltinId::Clear, 0, 3);
            SetArgRange(BuiltinId::Csrlin, 0, 0);
            SetArgRange(BuiltinId::Pos, 1, 1);
            SetArgRange(BuiltinId::Pen, 1, 1);
            SetArgRange(BuiltinId::Command, 0, 1);
            SetArgRange(BuiltinId::CommandCount, 0, 0);
            SetArgRange(BuiltinId::CompileDate, 0, 0);
            SetArgRange(BuiltinId::CompilerVersion, 0, 0);
            SetArgRange(BuiltinId::CompileTime, 0, 0);
            SetArgRange(BuiltinId::Date, 0, 0);
            SetArgRange(BuiltinId::Time, 0, 0);
            SetArgRange(BuiltinId::Inkey, 0, 0);
            SetArgRange(BuiltinId::Clipboard, 0, 0);
            SetArgRange(BuiltinId::Cwd, 0, 0);
            SetArgRange(BuiltinId::StartDir, 0, 0);
            SetArgRange(BuiltinId::StrCmp, 2, 2);
            SetArgRange(BuiltinId::StrICmp, 2, 2);
            SetArgRange(BuiltinId::OperatingSystem, 0, 0);
            SetArgRange(BuiltinId::Title, 1, 1);
            SetArgRange(BuiltinId::TitleDollar, 0, 0);

            // Numeric type conversions
            SetArgRange(BuiltinId::CInt, 1, 1);
            SetArgRange(BuiltinId::CLng, 1, 1);
            SetArgRange(BuiltinId::CSng, 1, 1);
            SetArgRange(BuiltinId::CDbl, 1, 1);

            // CV/MK string conversion
            SetArgRange(BuiltinId::Cvd, 1, 1);
            SetArgRange(BuiltinId::CvdMbf, 1, 1);
            SetArgRange(BuiltinId::Cvi, 1, 1);
            SetArgRange(BuiltinId::Cvl, 1, 1);
            SetArgRange(BuiltinId::Cvs, 1, 1);
            SetArgRange(BuiltinId::CvsMbf, 1, 1);
            SetArgRange(BuiltinId::Mkd, 1, 1);
            SetArgRange(BuiltinId::MkdMbf, 1, 1);
            SetArgRange(BuiltinId::Mki, 1, 1);
            SetArgRange(BuiltinId::Mkl, 1, 1);
            SetArgRange(BuiltinId::Mks, 1, 1);
            SetArgRange(BuiltinId::MksMbf, 1, 1);
            SetArgRange(BuiltinId::MkString, 2, 2);
            SetArgRange(BuiltinId::Cv, 2, 2);

            // File/IO functions
            SetArgRange(BuiltinId::Eof, 1, 1);
            SetArgRange(BuiltinId::Lof, 1, 1);
            SetArgRange(BuiltinId::Lpos, 1, 1);
            SetArgRange(BuiltinId::Loc, 1, 1);
            SetArgRange(BuiltinId::Seek, 1, 2);
            SetArgRange(BuiltinId::Ioctl, 2, 2);
            SetArgRange(BuiltinId::IoctlDollar, 1, 1);
            SetArgRange(BuiltinId::FileAttr, 2, 2);
            SetArgRange(BuiltinId::FileExists, 1, 1);
            SetArgRange(BuiltinId::Dir, 1, 1);
            SetArgRange(BuiltinId::FullPath, 1, 1);
            SetArgRange(BuiltinId::DirExists, 1, 1);
            SetArgRange(BuiltinId::EnvironCount, 0, 0);
            SetArgRange(BuiltinId::FreeFile, 0, 0);
            SetArgRange(BuiltinId::Fre, 1, 1);

            // Math functions
            SetArgRange(BuiltinId::Abs, 1, 1);
            SetArgRange(BuiltinId::Sgn, 1, 1);
            SetArgRange(BuiltinId::Int, 1, 1);
            SetArgRange(BuiltinId::Fix, 1, 1);
            SetArgRange(BuiltinId::Round, 1, 1);
            SetArgRange(BuiltinId::Ceil, 1, 1);
            SetArgRange(BuiltinId::Clamp, 3, 3);
            SetArgRange(BuiltinId::Max, 2, 2);
            SetArgRange(BuiltinId::Min, 2, 2);
            SetArgRange(BuiltinId::Sin, 1, 1);
            SetArgRange(BuiltinId::Cos, 1, 1);
            SetArgRange(BuiltinId::Tan, 1, 1);
            SetArgRange(BuiltinId::Atn, 1, 1);
            SetArgRange(BuiltinId::Log, 1, 1);
            SetArgRange(BuiltinId::Exp, 1, 1);
            SetArgRange(BuiltinId::Sqrt, 1, 1);
            SetArgRange(BuiltinId::Pi, 0, 1);
            SetArgRange(BuiltinId::ACos, 1, 1);
            SetArgRange(BuiltinId::ACosh, 1, 1);
            SetArgRange(BuiltinId::ASin, 1, 1);
            SetArgRange(BuiltinId::ASinh, 1, 1);
            SetArgRange(BuiltinId::ATanh, 1, 1);
            SetArgRange(BuiltinId::ArcSec, 1, 1);
            SetArgRange(BuiltinId::ArcCot, 1, 1);
            SetArgRange(BuiltinId::ArcCsc, 1, 1);
            SetArgRange(BuiltinId::Sec, 1, 1);
            SetArgRange(BuiltinId::Csc, 1, 1);
            SetArgRange(BuiltinId::Cot, 1, 1);
            SetArgRange(BuiltinId::Cosh, 1, 1);
            SetArgRange(BuiltinId::Sech, 1, 1);
            SetArgRange(BuiltinId::Sinh, 1, 1);
            SetArgRange(BuiltinId::Tanh, 1, 1);
            SetArgRange(BuiltinId::Csch, 1, 1);
            SetArgRange(BuiltinId::Coth, 1, 1);
            SetArgRange(BuiltinId::D2G, 1, 1);
            SetArgRange(BuiltinId::D2R, 1, 1);
            SetArgRange(BuiltinId::G2D, 1, 1);
            SetArgRange(BuiltinId::G2R, 1, 1);
            SetArgRange(BuiltinId::R2D, 1, 1);
            SetArgRange(BuiltinId::R2G, 1, 1);
            SetArgRange(BuiltinId::Atan2, 2, 2);
            SetArgRange(BuiltinId::Hypot, 2, 2);

            // Misc numeric/string functions
            SetArgRange(BuiltinId::Absolute, 1, -1);
            SetArgRange(BuiltinId::Len, 1, 1);
            SetArgRange(BuiltinId::Sadd, 1, 1);
            SetArgRange(BuiltinId::Varptr, 1, 1);
            SetArgRange(BuiltinId::VarptrDollar, 1, 1);
            SetArgRange(BuiltinId::Wait, 2, 3);
            SetArgRange(BuiltinId::Varseg, 1, 1);
            SetArgRange(BuiltinId::Spc, 1, 1);
            SetArgRange(BuiltinId::Tab, 1, 1);
            SetArgRange(BuiltinId::Inp, 1, 1);
            SetArgRange(BuiltinId::Peek, 1, 1);
            SetArgRange(BuiltinId::Poke, 2, 2);
            SetArgRange(BuiltinId::Run, 0, 1);
            SetArgRange(BuiltinId::Stick, 1, 2);
            SetArgRange(BuiltinId::Strig, 1, 2);
            SetArgRange(BuiltinId::Crc32, 1, 1);
            SetArgRange(BuiltinId::Adler32, 1, 1);
            SetArgRange(BuiltinId::Md5, 1, 1);
            SetArgRange(BuiltinId::Sha1, 1, 1);
            SetArgRange(BuiltinId::Sha256, 1, 1);
            SetArgRange(BuiltinId::Base64Encode, 1, 1);
            SetArgRange(BuiltinId::Base64Decode, 1, 1);
            SetArgRange(BuiltinId::Inflate, 1, 2);
            SetArgRange(BuiltinId::Deflate, 1, 2);

            // Graphics functions
            SetArgRange(BuiltinId::Alpha, 1, 2);
            SetArgRange(BuiltinId::Red, 1, 2);
            SetArgRange(BuiltinId::Green, 1, 2);
            SetArgRange(BuiltinId::Blue, 1, 2);
            SetArgRange(BuiltinId::Alpha32, 1, 1);
            SetArgRange(BuiltinId::Red32, 1, 1);
            SetArgRange(BuiltinId::Green32, 1, 1);
            SetArgRange(BuiltinId::Blue32, 1, 1);
            SetArgRange(BuiltinId::Hue32, 1, 1);
            SetArgRange(BuiltinId::Saturation32, 1, 1);
            SetArgRange(BuiltinId::Brightness32, 1, 1);
            SetArgRange(BuiltinId::Rgb32, 1, 4);
            SetArgRange(BuiltinId::Rgba32, 4, 4);
            SetArgRange(BuiltinId::Hsb32, 3, 3);
            SetArgRange(BuiltinId::Hsba32, 4, 4);
            SetArgRange(BuiltinId::Point, 1, 2);
            SetArgRange(BuiltinId::PMap, 2, 2);
            SetArgRange(BuiltinId::LoadImage, 1, 3);
            SetArgRange(BuiltinId::LoadFont, 1, 3);
            SetArgRange(BuiltinId::NewImage, 0, 3);
            SetArgRange(BuiltinId::CopyImage, 1, 2);
            SetArgRange(BuiltinId::PixelSize, 0, 1);
            SetArgRange(BuiltinId::BackgroundColor, 0, 1);
            SetArgRange(BuiltinId::Width, 0, 1);
            SetArgRange(BuiltinId::Height, 0, 1);
            SetArgRange(BuiltinId::FontWidth, 0, 1);
            SetArgRange(BuiltinId::FontHeight, 0, 1);
            SetArgRange(BuiltinId::UFontHeight, 0, 1);
            SetArgRange(BuiltinId::ULineSpacing, 0, 1);
            SetArgRange(BuiltinId::PrintWidth, 1, 2);
            SetArgRange(BuiltinId::UPrintWidth, 1, 3);
            SetArgRange(BuiltinId::UCharPos, 1, 4);
            SetArgRange(BuiltinId::PrintString, 3, -1);
            SetArgRange(BuiltinId::UPrintString, 3, -1);
            SetArgRange(BuiltinId::PrintImage, 0, 1);
            SetArgRange(BuiltinId::PrintMode, 0, 2);
            SetArgRange(BuiltinId::KeepBackground, 0, 0);
            SetArgRange(BuiltinId::OnlyBackground, 0, 0);
            SetArgRange(BuiltinId::FillBackground, 0, 0);
            SetArgRange(BuiltinId::DroppedFile, 0, 1);

            // Input device functions
            SetArgRange(BuiltinId::KeyDown, 1, 1);
            SetArgRange(BuiltinId::MouseButton, 1, 1);
            SetArgRange(BuiltinId::Axis, 1, 1);
            SetArgRange(BuiltinId::Button, 1, 1);
            SetArgRange(BuiltinId::ButtonChange, 1, 1);
            SetArgRange(BuiltinId::Wheel, 1, 1);
            SetArgRange(BuiltinId::LastAxis, 1, 1);
            SetArgRange(BuiltinId::LastButton, 1, 1);
            SetArgRange(BuiltinId::LastWheel, 1, 1);
            SetArgRange(BuiltinId::Device, 1, 1);
            SetArgRange(BuiltinId::DeviceInput, 0, 1);
            SetArgRange(BuiltinId::MouseButton, 1, 1);
            SetArgRange(BuiltinId::MouseCursor, 1, 3);
            SetArgRange(BuiltinId::MouseDisabled, 0, 0);
            SetArgRange(BuiltinId::MouseHidden, 0, 0);
            SetArgRange(BuiltinId::MouseHide, 0, 1);
            SetArgRange(BuiltinId::MouseInput, 0, 0);
            SetArgRange(BuiltinId::MouseMove, 2, 2);
            SetArgRange(BuiltinId::MouseMovementX, 0, 0);
            SetArgRange(BuiltinId::MouseMovementY, 0, 0);
            SetArgRange(BuiltinId::MouseShow, 0, 0);
            SetArgRange(BuiltinId::MouseWheel, 0, 1);
            SetArgRange(BuiltinId::MouseX, 0, 0);
            SetArgRange(BuiltinId::MouseY, 0, 0);
            SetArgRange(BuiltinId::Devices, 0, 0);
            SetArgRange(BuiltinId::KeyHit, 0, 0);
            SetArgRange(BuiltinId::CapsLock, 0, 1);
            SetArgRange(BuiltinId::NumLock, 0, 1);
            SetArgRange(BuiltinId::ScrollLock, 0, 1);

            // Dialog/network functions
            SetArgRange(BuiltinId::Beep, 0, 0);
            SetArgRange(BuiltinId::Cls, 0, 3);
            SetArgRange(BuiltinId::NotifyPopup, 0, 3);
            SetArgRange(BuiltinId::MessageBox, 0, 5);
            SetArgRange(BuiltinId::InputBox, 0, 3);
            SetArgRange(BuiltinId::OpenFileDialog, 0, 5);
            SetArgRange(BuiltinId::SaveFileDialog, 0, 4);
            SetArgRange(BuiltinId::SelectFolderDialog, 0, 2);
            SetArgRange(BuiltinId::ColorChooserDialog, 0, 2);
            SetArgRange(BuiltinId::SetAlpha, 4, 4);
            SetArgRange(BuiltinId::OpenHost, 0, 1);
            SetArgRange(BuiltinId::OpenClient, 0, 1);
            SetArgRange(BuiltinId::OpenConnection, 1, 1);
            SetArgRange(BuiltinId::Connected, 1, 1);
            SetArgRange(BuiltinId::ConnectionAddress, 1, 1);
            SetArgRange(BuiltinId::StatusCode, 1, 1);
            SetArgRange(BuiltinId::EncodeURL, 1, 1);
            SetArgRange(BuiltinId::DecodeURL, 1, 1);
            SetArgRange(BuiltinId::SndOpen, 1, 2);
            SetArgRange(BuiltinId::SndCopy, 1, 1);
            SetArgRange(BuiltinId::SndLen, 1, 1);
            SetArgRange(BuiltinId::SndGetPos, 1, 1);
            SetArgRange(BuiltinId::SndNew, 3, 4);
            SetArgRange(BuiltinId::SndOpenRaw, 0, 0);
            SetArgRange(BuiltinId::SndPlaying, 1, 1);
            SetArgRange(BuiltinId::SndPaused, 1, 1);
            SetArgRange(BuiltinId::SndRate, 0, 0);
            SetArgRange(BuiltinId::SndRawLen, 0, 1);
            SetArgRange(BuiltinId::MemSound, 1, 2);
            SetArgRange(BuiltinId::SndClose, 1, 1);
            SetArgRange(BuiltinId::SndPlay, 1, 1);
            SetArgRange(BuiltinId::SndLoop, 1, 1);
            SetArgRange(BuiltinId::SndStop, 1, 1);
            SetArgRange(BuiltinId::SndPause, 1, 1);
            SetArgRange(BuiltinId::SndSetPos, 2, 2);
            SetArgRange(BuiltinId::SndLimit, 2, 2);
            SetArgRange(BuiltinId::SndVol, 2, 2);
            SetArgRange(BuiltinId::SndBal, 1, 5);
            SetArgRange(BuiltinId::SndPlayCopy, 1, 4);
            SetArgRange(BuiltinId::SndPlayFile, 1, 3);
            SetArgRange(BuiltinId::SndRaw, 1, 3);
            SetArgRange(BuiltinId::SndRawBatch, 1, 4);
            SetArgRange(BuiltinId::SndRawDone, 0, 1);
            SetArgRange(BuiltinId::MidiSoundBank, 1, 2);
            SetArgRange(BuiltinId::Sound, 0, 7);
            SetArgRange(BuiltinId::Play, 0, 4);
            SetArgRange(BuiltinId::Wave, 1, 3);

            // Statements with zero arguments when invoked as functions
            SetArgRange(BuiltinId::Shell, 0, 1);
            SetArgRange(BuiltinId::ShellHide, 1, 1);
            SetArgRange(BuiltinId::Name, 2, 2);
            SetArgRange(BuiltinId::Screen, 0, -1);
            SetArgRange(BuiltinId::Icon, 0, 2);
            SetArgRange(BuiltinId::KeyClear, 0, 1);
            SetArgRange(BuiltinId::LogError, 1, 1);
            SetArgRange(BuiltinId::LogInfo, 1, 1);
            SetArgRange(BuiltinId::LogMinLevel, 0, 1);
            SetArgRange(BuiltinId::LogTrace, 1, 1);
            SetArgRange(BuiltinId::LogWarn, 1, 1);
            SetArgRange(BuiltinId::MapUnicode, 1, 2);
            SetArgRange(BuiltinId::Dest, 0, 1);
            SetArgRange(BuiltinId::Delay, 1, 1);
            SetArgRange(BuiltinId::Sleep, 0, 1);
            SetArgRange(BuiltinId::DepthBuffer, 0, 1);
            SetArgRange(BuiltinId::Source, 0, 1);
            SetArgRange(BuiltinId::Console, 0, 1);
            SetArgRange(BuiltinId::ConsoleInput, 0, 0);
            SetArgRange(BuiltinId::Cinp, 0, 0);
            SetArgRange(BuiltinId::ClipboardImage, 0, 0);
            SetArgRange(BuiltinId::AutoDisplay, 0, 0);
            SetArgRange(BuiltinId::Display, 0, 0);
            SetArgRange(BuiltinId::DisplayOrder, 0, 4);
            SetArgRange(BuiltinId::GlRender, 1, 1);
            SetArgRange(BuiltinId::Timer, 0, 2);
            SetArgRange(BuiltinId::Signal, 0, 2);
            SetArgRange(BuiltinId::UEvent, 0, 1);
            SetArgRange(BuiltinId::SetUEvent, 0, 1);
            SetArgRange(BuiltinId::Randomize, 0, 1);
            SetArgRange(BuiltinId::Rnd, 0, 1);
            SetArgRange(BuiltinId::ScreenExists, 0, 0);
            SetArgRange(BuiltinId::ScreenIcon, 0, 0);
            SetArgRange(BuiltinId::ScreenClick, 2, 3);
            SetArgRange(BuiltinId::ScreenX, 0, 0);
            SetArgRange(BuiltinId::ScreenY, 0, 0);
            SetArgRange(BuiltinId::ScreenImage, 0, 4);
            SetArgRange(BuiltinId::ScreenMove, 1, 2);
            SetArgRange(BuiltinId::ScreenPrint, 1, 1);
            SetArgRange(BuiltinId::Middle, 0, 0);
            SetArgRange(BuiltinId::DesktopWidth, 0, 0);
            SetArgRange(BuiltinId::DesktopHeight, 0, 0);
            SetArgRange(BuiltinId::DesktopRefreshRate, 0, 0);
            SetArgRange(BuiltinId::Uptime, 0, 0);
            SetArgRange(BuiltinId::WindowHandle, 0, 1);
            SetArgRange(BuiltinId::WindowHasFocus, 0, 0);
            SetArgRange(BuiltinId::WindowSizeLimit, 0, 6);
            SetArgRange(BuiltinId::Resize, 0, 1);
            SetArgRange(BuiltinId::ResizeWidth, 0, 0);
            SetArgRange(BuiltinId::ReadBit, 2, 2);
            SetArgRange(BuiltinId::ResetBit, 2, 2);
            SetArgRange(BuiltinId::SetBit, 2, 2);
            SetArgRange(BuiltinId::ToggleBit, 2, 2);
            SetArgRange(BuiltinId::ResizeHeight, 0, 0);
            SetArgRange(BuiltinId::Err, 0, 0);
            SetArgRange(BuiltinId::Erl, 0, 0);
            SetArgRange(BuiltinId::ErrorLine, 0, 0);
            SetArgRange(BuiltinId::ErrorFile, 0, 0);
            SetArgRange(BuiltinId::InclErrorLine, 0, 0);
            SetArgRange(BuiltinId::InclErrorFile, 0, 0);
            SetArgRange(BuiltinId::ErrorMessage, 0, 1);
            SetArgRange(BuiltinId::Exit, 0, 0);
            SetArgRange(BuiltinId::Limit, 1, 1);
            SetArgRange(BuiltinId::FinishDrop, 0, 0);
            SetArgRange(BuiltinId::TotalDroppedFiles, 0, 0);
            SetArgRange(BuiltinId::AcceptFileDrop, 0, 1);
            SetArgRange(BuiltinId::AllowFullscreen, 0, 2);
            SetArgRange(BuiltinId::Fullscreen, 0, 2);
            SetArgRange(BuiltinId::Smooth, 0, 0);
            SetArgRange(BuiltinId::ControlChr, 0, 1);
            SetArgRange(BuiltinId::Blend, 0, 1);
            SetArgRange(BuiltinId::DontBlend, 0, 1);
            SetArgRange(BuiltinId::Blink, 0, 1);
            SetArgRange(BuiltinId::Rgb, 1, 4);
            SetArgRange(BuiltinId::Rgba, 3, 5);
            SetArgRange(BuiltinId::PaletteColor, 1, 3);
            SetArgRange(BuiltinId::ClearColor, 0, 2);
            SetArgRange(BuiltinId::DefaultColor, 0, 1);
            SetArgRange(BuiltinId::CopyPalette, 2, 2);
            SetArgRange(BuiltinId::NoneValue, 0, 0);

            SetArgRange(BuiltinId::SaveImage, 1, 3);
            SetArgRange(BuiltinId::FreeTimer, 0, 0);
            SetArgRange(BuiltinId::FreeFont, 0, 1);
            SetArgRange(BuiltinId::PutImage, 2, -1);
            SetArgRange(BuiltinId::Font, 0, 2);
            SetArgRange(BuiltinId::PrintString, 3, -1);
            SetArgRange(BuiltinId::UPrintString, 3, -1);
            SetArgRange(BuiltinId::MemCopy, 0, -1);
            SetArgRange(BuiltinId::MemPut, 0, -1);
            SetArgRange(BuiltinId::Bload, 1, 3);
            SetArgRange(BuiltinId::Bsave, 2, 4);
            SetArgRange(BuiltinId::MemFill, 0, -1);
            SetArgRange(BuiltinId::MemFree, 0, -1);
            SetArgRange(BuiltinId::MemNew, 1, 1);
            SetArgRange(BuiltinId::MemGet, 3, 3);
            SetArgRange(BuiltinId::Mem, 1, 1);
            SetArgRange(BuiltinId::MemElement, 1, 1);
            SetArgRange(BuiltinId::MemExists, 1, 1);
            SetArgRange(BuiltinId::MemImage, 0, 2);
            SetArgRange(BuiltinId::Offset, 1, 1);
            SetArgRange(BuiltinId::Iif, 3, 3);
            SetArgRange(BuiltinId::Rol, 2, 2);
            SetArgRange(BuiltinId::Ror, 2, 2);
            SetArgRange(BuiltinId::Shl, 2, 2);
            SetArgRange(BuiltinId::Shr, 2, 2);
        }
    };

} // namespace QBC
