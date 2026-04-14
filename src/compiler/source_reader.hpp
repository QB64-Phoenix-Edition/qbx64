// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include "qb45_decoder.hpp"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace QBC {

    enum class SourceFormat : int32_t {
        PlainText = 0,
        Tokenized = 1,
        TokenizedProtected = 2,
        QuickBinary = 3,
    };

    struct SourceReadResult {
        bool ok = false;
        std::string text;
        std::string error;
        SourceFormat format = SourceFormat::PlainText;
    };

    class SourceReader {
      public:
        SourceReadResult ReadFile(std::string_view filePath) const {
            SourceReadResult out;

            std::ifstream in(std::string(filePath), std::ios::binary);
            if (!in) {
                out.error = "unable to open input file";
                return out;
            }

            std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (bytes.empty()) {
                out.ok = true;
                out.text.clear();
                out.format = SourceFormat::PlainText;
                return out;
            }

            if (LooksLikeText_(bytes)) {
                out.ok = true;
                out.text = NormalizeText_(bytes);
                out.format = SourceFormat::PlainText;
                return out;
            }

            if (LooksLikeQuickBinary_(bytes)) {
                out.format = SourceFormat::QuickBinary;
                std::string quickText;
                Qb45Decoder decoder;
                if (decoder.Decode(bytes, quickText)) {
                    out.ok = true;
                    out.text = std::move(quickText);
                    return out;
                }
                out.error = "QuickBASIC/PDS/VBDOS quick-load binary could not be decoded";
                return out;
            }

            std::string gwText;
            SourceFormat gwFormat = SourceFormat::Tokenized;
            if (DecodeGwBasicFile_(bytes, gwText, gwFormat)) {
                out.ok = true;
                out.text = std::move(gwText);
                out.format = gwFormat;
                return out;
            }

            out.error = "unable to decode tokenized BASIC source";
            out.format = SourceFormat::Tokenized;
            return out;
        }

      private:
        static bool LooksLikeQuickBinary_(const std::vector<uint8_t> &bytes) {
            if (bytes.size() < 4) {
                return false;
            }
            uint16_t marker = static_cast<uint16_t>(bytes[0] | (bytes[1] << 8));
            return marker == 252 || marker == 764 || marker == 2300;
        }

        static bool LooksLikeText_(const std::vector<uint8_t> &bytes) {
            std::size_t printable = 0;
            std::size_t control = 0;
            for (uint8_t b : bytes) {
                if (b == 0) {
                    return false;
                }
                if (b == 9 || b == 10 || b == 13 || (b >= 32 && b < 127)) {
                    ++printable;
                } else {
                    ++control;
                }
            }
            return printable >= control * 8;
        }

        static std::string NormalizeText_(const std::vector<uint8_t> &bytes) {
            std::string out;
            out.reserve(bytes.size());
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                uint8_t b = bytes[i];
                if (b == '\r') {
                    if (i + 1 < bytes.size() && bytes[i + 1] == '\n') {
                        ++i;
                    }
                    out.push_back('\n');
                } else {
                    out.push_back(static_cast<char>(b));
                }
            }
            return out;
        }

        static bool DecodeGwBasicFile_(const std::vector<uint8_t> &bytes, std::string &outText, SourceFormat &outFormat) {
            if (bytes.empty()) {
                return false;
            }

            if (bytes[0] != 0xFF && bytes[0] != 0xFE) {
                return false;
            }

            std::vector<uint8_t> decoded(bytes);
            if (decoded[0] == 0xFE) {
                UnprotectGwBasic_(decoded);
                outFormat = SourceFormat::TokenizedProtected;
            } else {
                outFormat = SourceFormat::Tokenized;
            }

            return DecodeGwTokenizedBody_(decoded, outText);
        }

        static void UnprotectGwBasic_(std::vector<uint8_t> &bytes) {
            static constexpr uint8_t key13[13] = {0xA9, 0x84, 0x8D, 0xCD, 0x75, 0x83, 0x43, 0x63, 0x24, 0x83, 0x19, 0xF7, 0x9A};
            static constexpr uint8_t key11[11] = {0x1E, 0x1D, 0xC4, 0x77, 0x26, 0x97, 0xE0, 0x74, 0x59, 0x88, 0x7C};

            if (bytes.empty()) {
                return;
            }

            bytes[0] = 0xFF;
            if (bytes.size() <= 2) {
                return;
            }
            uint8_t idx11 = 0;
            uint8_t idx13 = 0;
            // PC-BASIC/GW-BASIC decryption drops the final EOF marker byte from the transform pass.
            const std::size_t transformEnd = bytes.size() - 1;
            for (std::size_t i = 1; i < transformEnd; ++i) {
                uint8_t value = bytes[i];
                value = static_cast<uint8_t>(value - static_cast<uint8_t>(11 - idx11));
                value = static_cast<uint8_t>(value ^ key11[idx11]);
                value = static_cast<uint8_t>(value ^ key13[idx13]);
                value = static_cast<uint8_t>(value + static_cast<uint8_t>(13 - idx13));
                bytes[i] = value;

                idx11 = static_cast<uint8_t>((idx11 + 1) % 11);
                idx13 = static_cast<uint8_t>((idx13 + 1) % 13);
            }
        }

        static bool DecodeGwTokenizedBody_(const std::vector<uint8_t> &bytes, std::string &outText) {
            if (bytes.size() < 5 || bytes[0] != 0xFF) {
                return false;
            }

            outText.clear();
            std::size_t pos = 1;
            bool emittedAnyLine = false;

            while (pos + 4 <= bytes.size()) {
                const uint16_t nextLinePtr = ReadLe16_(bytes, pos);
                if (nextLinePtr == 0) {
                    break;
                }

                const uint16_t lineNo = ReadLe16_(bytes, pos + 2);
                pos += 4;

                if (emittedAnyLine) {
                    outText.push_back('\n');
                }
                emittedAnyLine = true;

                outText += std::to_string(lineNo);
                outText.push_back(' ');

                while (pos < bytes.size()) {
                    if (bytes[pos] == 0x00) {
                        ++pos;
                        break;
                    }
                    if (!DecodeGwToken_(bytes, pos, outText)) {
                        return false;
                    }
                }
            }

            // Ctrl-Z is the canonical file EOF marker for GW-BASIC saves.
            // Some files carry trailing container/padding bytes after it.
            if (pos < bytes.size() && bytes[pos] == 0x1A) {
                return emittedAnyLine;
            }

            while (pos < bytes.size() && bytes[pos] == 0x00) {
                ++pos;
            }

            if (pos < bytes.size() && bytes[pos] == 0x1A) {
                return emittedAnyLine;
            }

            return emittedAnyLine && pos == bytes.size();
        }

        static bool DecodeGwToken_(const std::vector<uint8_t> &bytes, std::size_t &pos, std::string &outText) {
            if (pos >= bytes.size()) {
                return false;
            }

            if (bytes[pos] == 0x3A && pos + 1 < bytes.size() && bytes[pos + 1] == 0xA1) {
                outText += "ELSE";
                pos += 2;
                return true;
            }
            if (bytes[pos] == 0x3A && pos + 2 < bytes.size() && bytes[pos + 1] == 0x8F && bytes[pos + 2] == 0xD9) {
                outText += "'";
                pos += 3;
                return true;
            }
            if (bytes[pos] == 0xB1 && pos + 1 < bytes.size() && bytes[pos + 1] == 0xE9) {
                outText += "WHILE";
                pos += 2;
                return true;
            }

            const uint8_t token = bytes[pos++];
            if (token >= 0x20 && token <= 0x7E) {
                outText.push_back(static_cast<char>(token));
                return true;
            }

            switch (token) {
            case 0x0B:
                if (!NeedBytes_(bytes, pos, 2)) {
                    return false;
                }
                outText += "&O";
                outText += ToOctString_(ReadLe16_(bytes, pos));
                pos += 2;
                return true;
            case 0x0C:
                if (!NeedBytes_(bytes, pos, 2)) {
                    return false;
                }
                outText += "&H";
                outText += ToHexString_(ReadLe16_(bytes, pos));
                pos += 2;
                return true;
            case 0x0E:
                if (!NeedBytes_(bytes, pos, 2)) {
                    return false;
                }
                outText += std::to_string(ReadLe16_(bytes, pos));
                pos += 2;
                return true;
            case 0x0F:
                if (!NeedBytes_(bytes, pos, 1)) {
                    return false;
                }
                outText += std::to_string(static_cast<uint32_t>(bytes[pos]));
                ++pos;
                return true;
            case 0x1C:
                if (!NeedBytes_(bytes, pos, 2)) {
                    return false;
                }
                outText += std::to_string(static_cast<int16_t>(ReadLe16_(bytes, pos)));
                pos += 2;
                return true;
            case 0x1D:
                if (!NeedBytes_(bytes, pos, 4)) {
                    return false;
                }
                outText += FormatFloat_(ReadMbf32_(bytes, pos), 9);
                pos += 4;
                return true;
            case 0x1F:
                if (!NeedBytes_(bytes, pos, 8)) {
                    return false;
                }
                outText += FormatFloat_(ReadMbf64_(bytes, pos), 17);
                pos += 8;
                return true;
            default:
                break;
            }

            if (token >= 0x11 && token <= 0x1B) {
                outText += std::to_string(static_cast<uint32_t>(token - 0x11));
                return true;
            }

            if (token >= 0x81 && token <= 0xF4) {
                const char *kw = LookupGwToken_(token);
                if (!kw) {
                    return false;
                }
                outText += kw;
                return true;
            }

            if ((token == 0xFD || token == 0xFE || token == 0xFF) && NeedBytes_(bytes, pos, 1)) {
                const uint16_t ext = static_cast<uint16_t>((static_cast<uint16_t>(token) << 8) | bytes[pos]);
                ++pos;
                const char *kw = LookupGwToken_(ext);
                if (!kw) {
                    return false;
                }
                outText += kw;
                return true;
            }

            return false;
        }

        static uint16_t ReadLe16_(const std::vector<uint8_t> &bytes, std::size_t pos) {
            return static_cast<uint16_t>(bytes[pos] | (static_cast<uint16_t>(bytes[pos + 1]) << 8));
        }

        static bool NeedBytes_(const std::vector<uint8_t> &bytes, std::size_t pos, std::size_t count) {
            return pos + count <= bytes.size();
        }

        static std::string ToOctString_(uint16_t value) {
            std::ostringstream stream;
            stream << std::oct << value;
            return stream.str();
        }

        static std::string ToHexString_(uint16_t value) {
            std::ostringstream stream;
            stream << std::uppercase << std::hex << value;
            return stream.str();
        }

        static double ReadMbf32_(const std::vector<uint8_t> &bytes, std::size_t pos) {
            const uint8_t b0 = bytes[pos];
            const uint8_t b1 = bytes[pos + 1];
            const uint8_t b2 = bytes[pos + 2];
            const uint8_t exponentByte = bytes[pos + 3];
            if (exponentByte == 0) {
                return 0.0;
            }

            const int32_t exponent = static_cast<int32_t>(exponentByte) - 129;
            const uint32_t mantissa = static_cast<uint32_t>(b0) | (static_cast<uint32_t>(b1) << 8) | (static_cast<uint32_t>(b2 | 0x80) << 16);
            long double value = std::ldexp(static_cast<long double>(mantissa), exponent - 23);
            if ((b2 & 0x80) != 0) {
                value = -value;
            }
            return static_cast<double>(value);
        }

        static double ReadMbf64_(const std::vector<uint8_t> &bytes, std::size_t pos) {
            const uint8_t b0 = bytes[pos];
            const uint8_t b1 = bytes[pos + 1];
            const uint8_t b2 = bytes[pos + 2];
            const uint8_t b3 = bytes[pos + 3];
            const uint8_t b4 = bytes[pos + 4];
            const uint8_t b5 = bytes[pos + 5];
            const uint8_t b6 = bytes[pos + 6];
            const uint8_t exponentByte = bytes[pos + 7];
            if (exponentByte == 0) {
                return 0.0;
            }

            const int32_t exponent = static_cast<int32_t>(exponentByte) - 129;
            const uint64_t mantissa = static_cast<uint64_t>(b0) | (static_cast<uint64_t>(b1) << 8) | (static_cast<uint64_t>(b2) << 16) |
                                      (static_cast<uint64_t>(b3) << 24) | (static_cast<uint64_t>(b4) << 32) | (static_cast<uint64_t>(b5) << 40) |
                                      (static_cast<uint64_t>(b6 | 0x80) << 48);
            long double value = std::ldexp(static_cast<long double>(mantissa), exponent - 55);
            if ((b6 & 0x80) != 0) {
                value = -value;
            }
            return static_cast<double>(value);
        }

        static std::string FormatFloat_(double value, int32_t precision) {
            std::ostringstream stream;
            stream << std::setprecision(precision) << std::defaultfloat << value;
            std::string text = stream.str();
            if (text.find('.') == std::string::npos && text.find('E') == std::string::npos && text.find('e') == std::string::npos) {
                text += ".0";
            }
            return text;
        }

        static const char *LookupGwToken_(uint16_t token) {
            switch (token) {
            case 0x81:
                return "END";
            case 0x82:
                return "FOR";
            case 0x83:
                return "NEXT";
            case 0x84:
                return "DATA";
            case 0x85:
                return "INPUT";
            case 0x86:
                return "DIM";
            case 0x87:
                return "READ";
            case 0x88:
                return "LET";
            case 0x89:
                return "GOTO";
            case 0x8A:
                return "RUN";
            case 0x8B:
                return "IF";
            case 0x8C:
                return "RESTORE";
            case 0x8D:
                return "GOSUB";
            case 0x8E:
                return "RETURN";
            case 0x8F:
                return "REM";
            case 0x90:
                return "STOP";
            case 0x91:
                return "PRINT";
            case 0x92:
                return "CLEAR";
            case 0x93:
                return "LIST";
            case 0x94:
                return "NEW";
            case 0x95:
                return "ON";
            case 0x96:
                return "WAIT";
            case 0x97:
                return "DEF";
            case 0x98:
                return "POKE";
            case 0x99:
                return "CONT";
            case 0x9C:
                return "OUT";
            case 0x9D:
                return "LPRINT";
            case 0x9E:
                return "LLIST";
            case 0xA0:
                return "WIDTH";
            case 0xA1:
                return "ELSE";
            case 0xA2:
                return "TRON";
            case 0xA3:
                return "TROFF";
            case 0xA4:
                return "SWAP";
            case 0xA5:
                return "ERASE";
            case 0xA6:
                return "EDIT";
            case 0xA7:
                return "ERROR";
            case 0xA8:
                return "RESUME";
            case 0xA9:
                return "DELETE";
            case 0xAA:
                return "AUTO";
            case 0xAB:
                return "RENUM";
            case 0xAC:
                return "DEFSTR";
            case 0xAD:
                return "DEFINT";
            case 0xAE:
                return "DEFSNG";
            case 0xAF:
                return "DEFDBL";
            case 0xB0:
                return "LINE";
            case 0xB1:
                return "WHILE";
            case 0xB2:
                return "WEND";
            case 0xB3:
                return "CALL";
            case 0xB7:
                return "WRITE";
            case 0xB8:
                return "OPTION";
            case 0xB9:
                return "RANDOMIZE";
            case 0xBA:
                return "OPEN";
            case 0xBB:
                return "CLOSE";
            case 0xBC:
                return "LOAD";
            case 0xBD:
                return "MERGE";
            case 0xBE:
                return "SAVE";
            case 0xBF:
                return "COLOR";
            case 0xC0:
                return "CLS";
            case 0xC1:
                return "MOTOR";
            case 0xC2:
                return "BSAVE";
            case 0xC3:
                return "BLOAD";
            case 0xC4:
                return "SOUND";
            case 0xC5:
                return "BEEP";
            case 0xC6:
                return "PSET";
            case 0xC7:
                return "PRESET";
            case 0xC8:
                return "SCREEN";
            case 0xC9:
                return "KEY";
            case 0xCA:
                return "LOCATE";
            case 0xCC:
                return "TO";
            case 0xCD:
                return "THEN";
            case 0xCE:
                return "TAB(";
            case 0xCF:
                return "STEP";
            case 0xD0:
                return "USR";
            case 0xD1:
                return "FN";
            case 0xD2:
                return "SPC(";
            case 0xD3:
                return "NOT";
            case 0xD4:
                return "ERL";
            case 0xD5:
                return "ERR";
            case 0xD6:
                return "STRING$";
            case 0xD7:
                return "USING";
            case 0xD8:
                return "INSTR";
            case 0xD9:
                return "'";
            case 0xDA:
                return "VARPTR";
            case 0xDB:
                return "CSRLIN";
            case 0xDC:
                return "POINT";
            case 0xDD:
                return "OFF";
            case 0xDE:
                return "INKEY$";
            case 0xE6:
                return ">";
            case 0xE7:
                return "=";
            case 0xE8:
                return "<";
            case 0xE9:
                return "+";
            case 0xEA:
                return "-";
            case 0xEB:
                return "*";
            case 0xEC:
                return "/";
            case 0xED:
                return "^";
            case 0xEE:
                return "AND";
            case 0xEF:
                return "OR";
            case 0xF0:
                return "XOR";
            case 0xF1:
                return "EQV";
            case 0xF2:
                return "IMP";
            case 0xF3:
                return "MOD";
            case 0xF4:
                return "\\";
            case 0xFD81:
                return "CVI";
            case 0xFD82:
                return "CVS";
            case 0xFD83:
                return "CVD";
            case 0xFD84:
                return "MKI$";
            case 0xFD85:
                return "MKS$";
            case 0xFD86:
                return "MKD$";
            case 0xFD8B:
                return "EXTERR";
            case 0xFE81:
                return "FILES";
            case 0xFE82:
                return "FIELD";
            case 0xFE83:
                return "SYSTEM";
            case 0xFE84:
                return "NAME";
            case 0xFE85:
                return "LSET";
            case 0xFE86:
                return "RSET";
            case 0xFE87:
                return "KILL";
            case 0xFE88:
                return "PUT";
            case 0xFE89:
                return "GET";
            case 0xFE8A:
                return "RESET";
            case 0xFE8B:
                return "COMMON";
            case 0xFE8C:
                return "CHAIN";
            case 0xFE8D:
                return "DATE$";
            case 0xFE8E:
                return "TIME$";
            case 0xFE8F:
                return "PAINT";
            case 0xFE90:
                return "COM";
            case 0xFE91:
                return "CIRCLE";
            case 0xFE92:
                return "DRAW";
            case 0xFE93:
                return "PLAY";
            case 0xFE94:
                return "TIMER";
            case 0xFE95:
                return "ERDEV";
            case 0xFE96:
                return "IOCTL";
            case 0xFE97:
                return "CHDIR";
            case 0xFE98:
                return "MKDIR";
            case 0xFE99:
                return "RMDIR";
            case 0xFE9A:
                return "SHELL";
            case 0xFE9B:
                return "ENVIRON";
            case 0xFE9C:
                return "VIEW";
            case 0xFE9D:
                return "WINDOW";
            case 0xFE9E:
                return "PMAP";
            case 0xFE9F:
                return "PALETTE";
            case 0xFEA0:
                return "LCOPY";
            case 0xFEA1:
                return "CALLS";
            case 0xFEA4:
                return "NOISE";
            case 0xFEA5:
                return "PCOPY";
            case 0xFEA6:
                return "TERM";
            case 0xFEA7:
                return "LOCK";
            case 0xFEA8:
                return "UNLOCK";
            case 0xFF81:
                return "LEFT$";
            case 0xFF82:
                return "RIGHT$";
            case 0xFF83:
                return "MID$";
            case 0xFF84:
                return "SGN";
            case 0xFF85:
                return "INT";
            case 0xFF86:
                return "ABS";
            case 0xFF87:
                return "SQR";
            case 0xFF88:
                return "RND";
            case 0xFF89:
                return "SIN";
            case 0xFF8A:
                return "LOG";
            case 0xFF8B:
                return "EXP";
            case 0xFF8C:
                return "COS";
            case 0xFF8D:
                return "TAN";
            case 0xFF8E:
                return "ATN";
            case 0xFF8F:
                return "FRE";
            case 0xFF90:
                return "INP";
            case 0xFF91:
                return "POS";
            case 0xFF92:
                return "LEN";
            case 0xFF93:
                return "STR$";
            case 0xFF94:
                return "VAL";
            case 0xFF95:
                return "ASC";
            case 0xFF96:
                return "CHR$";
            case 0xFF97:
                return "PEEK";
            case 0xFF98:
                return "SPACE$";
            case 0xFF99:
                return "OCT$";
            case 0xFF9A:
                return "HEX$";
            case 0xFF9B:
                return "LPOS";
            case 0xFF9C:
                return "CINT";
            case 0xFF9D:
                return "CSNG";
            case 0xFF9E:
                return "CDBL";
            case 0xFF9F:
                return "FIX";
            case 0xFFA0:
                return "PEN";
            case 0xFFA1:
                return "STICK";
            case 0xFFA2:
                return "STRIG";
            case 0xFFA3:
                return "EOF";
            case 0xFFA4:
                return "LOC";
            case 0xFFA5:
                return "LOF";
            default:
                return nullptr;
            }
        }

        static bool DecodeTokenizedProgram_(const std::vector<uint8_t> &bytes, std::size_t start, std::string &outText) {
            outText.clear();
            std::size_t pos = start;
            bool emitted = false;

            while (pos + 4 <= bytes.size()) {
                uint16_t nextPtr = static_cast<uint16_t>(bytes[pos] | (bytes[pos + 1] << 8));
                uint16_t lineNo = static_cast<uint16_t>(bytes[pos + 2] | (bytes[pos + 3] << 8));
                pos += 4;

                if (nextPtr == 0 && lineNo == 0) {
                    break;
                }

                if (emitted) {
                    outText.push_back('\n');
                }
                emitted = true;

                outText += std::to_string(lineNo);
                outText.push_back(' ');

                while (pos < bytes.size() && bytes[pos] != 0x00) {
                    uint8_t b = bytes[pos++];
                    if (b >= 32 && b < 127) {
                        outText.push_back(static_cast<char>(b));
                        continue;
                    }
                    if (b < 0x80) {
                        if (b == '\t' || b == '\r' || b == '\n') {
                            outText.push_back(' ');
                        } else {
                            outText += "<" + std::to_string(static_cast<int>(b)) + ">";
                        }
                        continue;
                    }
                    const char *kw = TokenKeyword_(b);
                    if (kw) {
                        outText += kw;
                    } else {
                        outText += "<TOK" + HexByte_(b) + ">";
                    }
                }

                if (pos >= bytes.size()) {
                    return true;
                }
                ++pos; // consume line terminator
            }

            return emitted;
        }

        static std::string HexByte_(uint8_t b) {
            static const char *hex = "0123456789ABCDEF";
            std::string out;
            out.push_back(hex[(b >> 4) & 0x0F]);
            out.push_back(hex[b & 0x0F]);
            return out;
        }

        static const char *TokenKeyword_(uint8_t t) {
            switch (t) {
            case 0x81:
                return "END";
            case 0x82:
                return "FOR";
            case 0x83:
                return "NEXT";
            case 0x84:
                return "DATA";
            case 0x85:
                return "INPUT";
            case 0x86:
                return "DIM";
            case 0x87:
                return "READ";
            case 0x88:
                return "LET";
            case 0x89:
                return "GOTO";
            case 0x8A:
                return "RUN";
            case 0x8B:
                return "IF";
            case 0x8C:
                return "RESTORE";
            case 0x8D:
                return "GOSUB";
            case 0x8E:
                return "RETURN";
            case 0x8F:
                return "REM";
            case 0x90:
                return "STOP";
            case 0x91:
                return "PRINT";
            case 0x92:
                return "CLEAR";
            case 0x93:
                return "LIST";
            case 0x94:
                return "NEW";
            case 0x95:
                return "ON";
            case 0x96:
                return "WAIT";
            case 0x97:
                return "DEF";
            case 0x98:
                return "POKE";
            case 0x99:
                return "CONT";
            case 0x9A:
                return "OUT";
            case 0x9B:
                return "LPRINT";
            case 0x9C:
                return "LLIST";
            case 0x9D:
                return "WIDTH";
            case 0x9E:
                return "ELSE";
            case 0x9F:
                return "TRON";
            case 0xA0:
                return "TROFF";
            case 0xA1:
                return "SWAP";
            case 0xA2:
                return "ERASE";
            case 0xA3:
                return "EDIT";
            case 0xA4:
                return "ERROR";
            case 0xA5:
                return "RESUME";
            case 0xA6:
                return "DELETE";
            case 0xA7:
                return "AUTO";
            case 0xA8:
                return "RENUM";
            case 0xA9:
                return "DEFSTR";
            case 0xAA:
                return "DEFINT";
            case 0xAB:
                return "DEFSNG";
            case 0xAC:
                return "DEFDBL";
            case 0xAD:
                return "LINE";
            case 0xAE:
                return "WHILE";
            case 0xAF:
                return "WEND";
            case 0xB0:
                return "CALL";
            case 0xB1:
                return "WRITE";
            case 0xB2:
                return "OPTION";
            case 0xB3:
                return "RANDOMIZE";
            case 0xB7:
                return "OPEN";
            case 0xB8:
                return "CLOSE";
            case 0xB9:
                return "LOAD";
            case 0xBA:
                return "MERGE";
            case 0xBB:
                return "SAVE";
            case 0xBC:
                return "COLOR";
            case 0xBD:
                return "CLS";
            case 0xBE:
                return "MOTOR";
            case 0xBF:
                return "BSAVE";
            case 0xC0:
                return "BLOAD";
            case 0xC1:
                return "SOUND";
            case 0xC2:
                return "BEEP";
            case 0xC3:
                return "PSET";
            case 0xC4:
                return "PRESET";
            case 0xC5:
                return "SCREEN";
            case 0xC6:
                return "KEY";
            case 0xC7:
                return "LOCATE";
            case 0xC8:
                return "TO";
            case 0xC9:
                return "THEN";
            case 0xCA:
                return "TAB(";
            case 0xCB:
                return "STEP";
            case 0xCC:
                return "USR";
            case 0xCD:
                return "FN";
            case 0xCE:
                return "SPC(";
            case 0xCF:
                return "NOT";
            case 0xD0:
                return "ERL";
            case 0xD1:
                return "ERR";
            case 0xD2:
                return "STRING$";
            case 0xD3:
                return "USING";
            case 0xD4:
                return "INSTR";
            case 0xD5:
                return "'";
            case 0xD6:
                return "VARPTR";
            case 0xD7:
                return "CSRLIN";
            case 0xD8:
                return "POINT";
            case 0xD9:
                return "OFF";
            case 0xDA:
                return "INKEY$";
            case 0xDB:
                return ">";
            case 0xDC:
                return "=";
            case 0xDD:
                return "<";
            case 0xDE:
                return "+";
            case 0xDF:
                return "-";
            case 0xE0:
                return "*";
            case 0xE1:
                return "/";
            case 0xE2:
                return "^";
            case 0xE3:
                return "AND";
            case 0xE4:
                return "OR";
            case 0xE5:
                return "XOR";
            case 0xE6:
                return "EQV";
            case 0xE7:
                return "IMP";
            case 0xE8:
                return "MOD";
            case 0xE9:
                return "\\";
            default:
                return nullptr;
            }
        }
    };

} // namespace QBC
