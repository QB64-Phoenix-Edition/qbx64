// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

#include <cctype>
#include <cstdint>
#include <fstream>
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
                if (DecodeTokenizedProgram_(bytes, 4, quickText)) {
                    out.ok = true;
                    out.text = std::move(quickText);
                    return out;
                }
                out.error = "QuickBASIC/PDS/VBDOS quick-load binary could not be decoded";
                return out;
            }

            bool protectedMode = false;
            std::size_t start = 0;
            if (bytes[0] == 0xFE || bytes[0] == 0xFD) {
                protectedMode = true;
                start = 1;
            } else if (bytes[0] == 0xFF) {
                start = 1;
            }

            std::string tokenizedText;
            if (!DecodeTokenizedProgram_(bytes, start, tokenizedText)) {
                out.error = protectedMode ? "unable to decode protected tokenized BASIC source" : "unable to decode tokenized BASIC source";
                out.format = protectedMode ? SourceFormat::TokenizedProtected : SourceFormat::Tokenized;
                return out;
            }

            out.ok = true;
            out.text = std::move(tokenizedText);
            out.format = protectedMode ? SourceFormat::TokenizedProtected : SourceFormat::Tokenized;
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
