// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "symbol_table.hpp"
#include "type_system.hpp"
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>

namespace QBC {

    struct BuiltinConstantDef {
        enum class ValueKind : uint8_t {
            Signed,
            Unsigned,
            Float,
            String,
        };

        std::shared_ptr<TypeRef> type;
        ValueKind valueKind = ValueKind::Signed;
        int64_t intValue = 0;
        uint64_t uintValue = 0;
        long double floatValue = 0.0L;
        std::string stringValue;
    };

    inline std::unordered_map<std::string, BuiltinConstantDef> BuildBuiltinConstants() {
        std::unordered_map<std::string, BuiltinConstantDef> map;

        auto addSigned = [&](std::string_view name, int64_t value, std::shared_ptr<TypeRef> type = BuiltinType::Long()) {
            BuiltinConstantDef def;
            def.type = type;
            def.valueKind = BuiltinConstantDef::ValueKind::Signed;
            def.intValue = value;
            map.emplace(CanonicalSymbolName(name), std::move(def));
        };

        auto addUnsigned = [&](std::string_view name, uint64_t value, std::shared_ptr<TypeRef> type = BuiltinType::UnsignedLong()) {
            BuiltinConstantDef def;
            def.type = type;
            def.valueKind = BuiltinConstantDef::ValueKind::Unsigned;
            def.uintValue = value;
            def.intValue = static_cast<int64_t>(value);
            map.emplace(CanonicalSymbolName(name), std::move(def));
        };

        auto addFloat = [&](std::string_view name, long double value, std::shared_ptr<TypeRef> type = BuiltinType::Double()) {
            BuiltinConstantDef def;
            def.type = type;
            def.valueKind = BuiltinConstantDef::ValueKind::Float;
            def.floatValue = value;
            def.intValue = static_cast<int64_t>(value);
            map.emplace(CanonicalSymbolName(name), std::move(def));
        };

        auto addString = [&](std::string_view name, std::string value) {
            BuiltinConstantDef def;
            def.type = BuiltinType::String();
            def.valueKind = BuiltinConstantDef::ValueKind::String;
            def.stringValue = std::move(value);
            map.emplace(CanonicalSymbolName(name), std::move(def));
        };

        addSigned("_TRUE", -1);
        addSigned("_FALSE", 0);
        addSigned("_LESS", -1);
        addSigned("_EQUAL", 0);
        addSigned("_GREATER", 1);

        addSigned("_HOST_FAILED", 0);
        addSigned("_CLIENT_FAILED", 0);
        addSigned("_CONNECTION_FAILED", 0);
        addSigned("_INVALID_IMAGE", -1);
        addSigned("_LOADFONT_FAILED", 0);
        addSigned("_SNDOPEN_FAILED", 0);

        addString("_STR_EMPTY", "");
        addString("_STR_CRLF", "\r\n");
        addString("_STR_LF", "\n");
        addString("_CHR_NUL", std::string("\0", 1));
#ifdef _WIN32
        addString("_STR_NAT_EOL", "\r\n");
#else
        addString("_STR_NAT_EOL", "\n");
#endif

        addFloat("_E", 2.71828182845904523536L, BuiltinType::Double());
        addFloat("_E##", 2.71828182845904523536L, BuiltinType::Float());

        addSigned("_LOG_TRACE", 1);
        addSigned("_LOG_INFO", 2);
        addSigned("_LOG_WARN", 3);
        addSigned("_LOG_ERROR", 4);
        addSigned("_LOG_NONE", 5);

        addSigned("_SECS_IN_MIN", 60);
        addSigned("_MINS_IN_HOUR", 60);
        addSigned("_HOURS_IN_DAY", 24);
        addSigned("_DAYS_IN_WEEK", 7);
        addSigned("_DAYS_IN_YEAR", 365);

        addSigned("_SECS_IN_HOUR", 3600);
        addSigned("_SECS_IN_DAY", 86400);
        addSigned("_SECS_IN_WEEK", 604800);
        addSigned("_SECS_IN_YEAR", 31536000);
        addSigned("_SECS_IN_LEAPYEAR", 31622400);
        addSigned("_MINS_IN_DAY", 1440);
        addSigned("_MINS_IN_WEEK", 10080);
        addSigned("_MINS_IN_YEAR", 525600);
        addSigned("_MINS_IN_LEAPYEAR", 527040);
        addSigned("_HOURS_IN_WEEK", 168);
        addSigned("_HOURS_IN_YEAR", 8760);
        addSigned("_HOURS_IN_LEAPYEAR", 8784);
        addSigned("_DAYS_IN_LEAPYEAR", 366);
        addSigned("_WEEKS_IN_YEAR", 52);
        addSigned("_WEEKS_IN_LEAPYEAR", 52);

        addSigned("_ONE_KB", 1024);
        addSigned("_ONE_MB", 1048576);
        addSigned("_ONE_GB", 1073741824);
        addSigned("_ONE_TB", 1099511627776LL, BuiltinType::Integer64());
        addSigned("_ONE_PB", 1125899906842624LL, BuiltinType::Integer64());
        addSigned("_ONE_EB", 1152921504606846976LL, BuiltinType::Integer64());

        addSigned("_SIZE_OF_BYTE", 1);
        addSigned("_SIZE_OF_INTEGER", 2);
        addSigned("_SIZE_OF_LONG", 4);
        addSigned("_SIZE_OF_INTEGER64", 8);
        addSigned("_SIZE_OF_SINGLE", 4);
        addSigned("_SIZE_OF_DOUBLE", 8);
        addSigned("_SIZE_OF_FLOAT", 32);
        addSigned("_SIZE_OF_OFFSET", static_cast<int64_t>(sizeof(void *)));

        addSigned("_LONG_MAX", 2147483647, BuiltinType::Long());
        addSigned("_LONG_MIN", -2147483647 - 1, BuiltinType::Long());
        addUnsigned("_ULONG_MIN", 0u, BuiltinType::UnsignedLong());
        addUnsigned("_ULONG_MAX", 4294967295u, BuiltinType::UnsignedLong());
        addSigned("_INTEGER64_MIN", std::numeric_limits<int64_t>::min(), BuiltinType::Integer64());
        addSigned("_INTEGER64_MAX", 9223372036854775807LL, BuiltinType::Integer64());
        addUnsigned("_UINTEGER64_MIN", 0ULL, BuiltinType::UnsignedInt64());
        addUnsigned("_UINTEGER64_MAX", 18446744073709551615ULL, BuiltinType::UnsignedInt64());

        if (sizeof(void *) >= sizeof(int64_t)) {
            addSigned("_OFFSET_MIN", std::numeric_limits<int64_t>::min(), BuiltinType::Offset());
            addSigned("_OFFSET_MAX", std::numeric_limits<int64_t>::max(), BuiltinType::Offset());
        } else {
            addSigned("_OFFSET_MIN", std::numeric_limits<int32_t>::min(), BuiltinType::Offset());
            addSigned("_OFFSET_MAX", std::numeric_limits<int32_t>::max(), BuiltinType::Offset());
        }

        if (sizeof(void *) >= sizeof(int64_t)) {
            addUnsigned("_UOFFSET_MIN", 0u, BuiltinType::UnsignedOff());
            addUnsigned("_UOFFSET_MAX", std::numeric_limits<uint64_t>::max(), BuiltinType::UnsignedOff());
        } else {
            addUnsigned("_UOFFSET_MIN", 0u, BuiltinType::UnsignedOff());
            addUnsigned("_UOFFSET_MAX", std::numeric_limits<uint32_t>::max(), BuiltinType::UnsignedOff());
        }

        const std::array<std::pair<const char *, int32_t>, 4> keyModifiers = {
            {{"_KEY_LSHIFT", 100304}, {"_KEY_RSHIFT", 100303}, {"_KEY_LCTRL", 100306}, {"_KEY_RCTRL", 100305}}};
        for (const auto &[name, value] : keyModifiers) {
            addSigned(name, value);
        }
        addSigned("_KEY_LALT", 100308);
        addSigned("_KEY_RALT", 100307);
        addSigned("_KEY_LAPPLE", 100310);
        addSigned("_KEY_RAPPLE", 100309);
        addSigned("_KEY_F1", 15104);
        addSigned("_KEY_F2", 15360);
        addSigned("_KEY_F3", 15616);
        addSigned("_KEY_F4", 15872);
        addSigned("_KEY_F5", 16128);
        addSigned("_KEY_F6", 16384);
        addSigned("_KEY_F7", 16640);
        addSigned("_KEY_F8", 16896);
        addSigned("_KEY_F9", 17152);
        addSigned("_KEY_F10", 17408);
        addSigned("_KEY_F11", 34048);
        addSigned("_KEY_F12", 34304);
        addSigned("_KEY_INSERT", 20992);
        addSigned("_KEY_DELETE", 21248);
        addSigned("_KEY_HOME", 18176);
        addSigned("_KEY_END", 20224);
        addSigned("_KEY_PAGEUP", 18688);
        addSigned("_KEY_PAGEDOWN", 20736);
        addSigned("_KEY_LEFT", 19200);
        addSigned("_KEY_RIGHT", 19712);
        addSigned("_KEY_UP", 18432);
        addSigned("_KEY_DOWN", 20480);
        addSigned("_KEY_BACKSPACE", 8);
        addSigned("_KEY_TAB", 9);
        addSigned("_KEY_ENTER", 13);
        addSigned("_KEY_ESC", 27);

        addSigned("_ERR_NONE", 0);
        addSigned("_ERR_NEXT_WITHOUT_FOR", 1);
        addSigned("_ERR_SYNTAX_ERROR", 2);
        addSigned("_ERR_RETURN_WITHOUT_GOSUB", 3);
        addSigned("_ERR_OUT_OF_DATA", 4);
        addSigned("_ERR_ILLEGAL_FUNCTION_CALL", 5);
        addSigned("_ERR_OVERFLOW", 6);
        addSigned("_ERR_OUT_OF_MEMORY", 7);
        addSigned("_ERR_LABEL_NOT_DEFINED", 8);
        addSigned("_ERR_SUBSCRIPT_OUT_OF_RANGE", 9);
        addSigned("_ERR_DUPLICATE_DEFINITION", 10);
        addSigned("_ERR_DIVISION_BY_ZERO", 11);
        addSigned("_ERR_TYPE_MISMATCH", 13);
        addSigned("_ERR_ARRAY_NOT_DEFINED", 38);
        addSigned("_ERR_INVALID_HANDLE", 258);

        addSigned("_BIT_MIN`", -1, BuiltinType::Bit());
        addSigned("_BIT_MAX`", 0, BuiltinType::Bit());
        addUnsigned("_UBIT_MIN~`", 0u, BuiltinType::UnsignedBit());
        addUnsigned("_UBIT_MAX~`", 1u, BuiltinType::UnsignedBit());
        addSigned("_BYTE_MIN%%", std::numeric_limits<int8_t>::min(), BuiltinType::Byte());
        addSigned("_BYTE_MAX%%", 127, BuiltinType::Byte());
        addUnsigned("_UBYTE_MIN~%%", 0u, BuiltinType::UnsignedByte());
        addUnsigned("_UBYTE_MAX~%%", 255u, BuiltinType::UnsignedByte());
        addSigned("_INTEGER_MIN%", std::numeric_limits<int16_t>::min(), BuiltinType::Integer());
        addSigned("_INTEGER_MAX%", 32767, BuiltinType::Integer());
        addUnsigned("_UINTEGER_MIN~%", 0u, BuiltinType::UnsignedInt());
        addUnsigned("_UINTEGER_MAX~%", 65535u, BuiltinType::UnsignedInt());
        addSigned("_LONG_MIN&", std::numeric_limits<int32_t>::min(), BuiltinType::Long());
        addSigned("_LONG_MAX&", 2147483647, BuiltinType::Long());
        addUnsigned("_ULONG_MIN~&", 0u, BuiltinType::UnsignedLong());
        addUnsigned("_ULONG_MAX~&", 4294967295u, BuiltinType::UnsignedLong());
        addSigned("_INTEGER64_MIN&&", std::numeric_limits<int64_t>::min(), BuiltinType::Integer64());
        addSigned("_INTEGER64_MAX&&", 9223372036854775807, BuiltinType::Integer64());
        addUnsigned("_UINTEGER64_MIN~&&", 0u, BuiltinType::UnsignedInt64());
        addUnsigned("_UINTEGER64_MAX~&&", 18446744073709551615u, BuiltinType::UnsignedInt64());
        addFloat("_SINGLE_MIN!", std::numeric_limits<float>::lowest(), BuiltinType::Single());
        addFloat("_SINGLE_MAX!", std::numeric_limits<float>::max(), BuiltinType::Single());
        addFloat("_SINGLE_MIN_FRAC!", std::numeric_limits<float>::min(), BuiltinType::Single());
        addFloat("_DOUBLE_MIN#", -1.797693134862315E+308L, BuiltinType::Double());
        addFloat("_DOUBLE_MAX#", 1.797693134862315E+308L, BuiltinType::Double());
        addFloat("_DOUBLE_MIN_FRAC#", std::numeric_limits<double>::min(), BuiltinType::Double());
        addFloat("_FLOAT_MIN##", std::numeric_limits<long double>::lowest(), BuiltinType::Float());
        addFloat("_FLOAT_MAX##", std::numeric_limits<long double>::max(), BuiltinType::Float());
        addFloat("_FLOAT_MIN_FRAC##", std::numeric_limits<long double>::min(), BuiltinType::Float());
        addSigned("_ASC_NUL", 0);
        addSigned("_ASC_SOH", 1);
        addString("_CHR_SOH", "\x01");
        addSigned("_ASC_STX", 2);
        addString("_CHR_STX", "\x02");
        addSigned("_ASC_ETX", 3);
        addString("_CHR_ETX", "\x03");
        addSigned("_ASC_EOT", 4);
        addString("_CHR_EOT", "\x04");
        addSigned("_ASC_ENQ", 5);
        addString("_CHR_ENQ", "\x05");
        addSigned("_ASC_ACK", 6);
        addString("_CHR_ACK", "\x06");
        addSigned("_ASC_BEL", 7);
        addString("_CHR_BEL", "\x07");
        addSigned("_ASC_BS", 8);
        addString("_CHR_BS", "\x08");
        addSigned("_ASC_HT", 9);
        addString("_CHR_HT", "\x09");
        addSigned("_ASC_LF", 10);
        addString("_CHR_LF", "\x0a");
        addSigned("_ASC_VT", 11);
        addString("_CHR_VT", "\x0b");
        addSigned("_ASC_FF", 12);
        addString("_CHR_FF", "\x0c");
        addSigned("_ASC_CR", 13);
        addString("_CHR_CR", "\x0d");
        addSigned("_ASC_SO", 14);
        addString("_CHR_SO", "\x0e");
        addSigned("_ASC_SI", 15);
        addString("_CHR_SI", "\x0f");
        addSigned("_ASC_DLE", 16);
        addString("_CHR_DLE", "\x10");
        addSigned("_ASC_DC1", 17);
        addString("_CHR_DC1", "\x11");
        addSigned("_ASC_DC2", 18);
        addString("_CHR_DC2", "\x12");
        addSigned("_ASC_DC3", 19);
        addString("_CHR_DC3", "\x13");
        addSigned("_ASC_DC4", 20);
        addString("_CHR_DC4", "\x14");
        addSigned("_ASC_NAK", 21);
        addString("_CHR_NAK", "\x15");
        addSigned("_ASC_SYN", 22);
        addString("_CHR_SYN", "\x16");
        addSigned("_ASC_ETB", 23);
        addString("_CHR_ETB", "\x17");
        addSigned("_ASC_CAN", 24);
        addString("_CHR_CAN", "\x18");
        addSigned("_ASC_EM", 25);
        addString("_CHR_EM", "\x19");
        addSigned("_ASC_SUB", 26);
        addString("_CHR_SUB", "\x1a");
        addSigned("_ASC_ESC", 27);
        addString("_CHR_ESC", "\x1b");
        addSigned("_ASC_FS", 28);
        addString("_CHR_FS", "\x1c");
        addSigned("_ASC_GS", 29);
        addString("_CHR_GS", "\x1d");
        addSigned("_ASC_RS", 30);
        addString("_CHR_RS", "\x1e");
        addSigned("_ASC_US", 31);
        addString("_CHR_US", "\x1f");
        addSigned("_ASC_DEL", 127);
        addString("_CHR_DEL", "\x7f");
        addSigned("_ASC_SPACE", 32);
        addString("_CHR_SPACE", " ");
        addSigned("_ASC_EXCLAMATION", 33);
        addString("_CHR_EXCLAMATION", "!");
        addSigned("_ASC_QUOTE", 34);
        addString("_CHR_QUOTE", "\x22");
        addSigned("_ASC_HASH", 35);
        addString("_CHR_HASH", "#");
        addSigned("_ASC_DOLLAR", 36);
        addString("_CHR_DOLLAR", "$");
        addSigned("_ASC_PERCENT", 37);
        addString("_CHR_PERCENT", "%");
        addSigned("_ASC_AMPERSAND", 38);
        addString("_CHR_AMPERSAND", "&");
        addSigned("_ASC_APOSTROPHE", 39);
        addString("_CHR_APOSTROPHE", "'");
        addSigned("_ASC_LEFTBRACKET", 40);
        addString("_CHR_LEFTBRACKET", "(");
        addSigned("_ASC_RIGHTBRACKET", 41);
        addString("_CHR_RIGHTBRACKET", ")");
        addSigned("_ASC_ASTERISK", 42);
        addString("_CHR_ASTERISK", "*");
        addSigned("_ASC_PLUS", 43);
        addString("_CHR_PLUS", "+");
        addSigned("_ASC_COMMA", 44);
        addString("_CHR_COMMA", ",");
        addSigned("_ASC_MINUS", 45);
        addString("_CHR_MINUS", "-");
        addSigned("_ASC_FULLSTOP", 46);
        addString("_CHR_FULLSTOP", ".");
        addSigned("_ASC_FORWARDSLASH", 47);
        addString("_CHR_FORWARDSLASH", "/");
        addSigned("_ASC_COLON", 58);
        addString("_CHR_COLON", ":");
        addSigned("_ASC_SEMICOLON", 59);
        addString("_CHR_SEMICOLON", ";");
        addSigned("_ASC_LESSTHAN", 60);
        addString("_CHR_LESSTHAN", "<");
        addSigned("_ASC_EQUAL", 61);
        addString("_CHR_EQUAL", "=");
        addSigned("_ASC_GREATERTHAN", 62);
        addString("_CHR_GREATERTHAN", ">");
        addSigned("_ASC_QUESTION", 63);
        addString("_CHR_QUESTION", "?");
        addSigned("_ASC_ATSIGN", 64);
        addString("_CHR_ATSIGN", "@");
        addSigned("_ASC_LEFTSQUAREBRACKET", 91);
        addString("_CHR_LEFTSQUAREBRACKET", "[");
        addSigned("_ASC_BACKSLASH", 92);
        addString("_CHR_BACKSLASH", "\x5c");
        addSigned("_ASC_RIGHTSQUAREBRACKET", 93);
        addString("_CHR_RIGHTSQUAREBRACKET", "]");
        addSigned("_ASC_CARET", 94);
        addString("_CHR_CARET", "^");
        addSigned("_ASC_UNDERSCORE", 95);
        addString("_CHR_UNDERSCORE", "_");
        addSigned("_ASC_GRAVE", 96);
        addString("_CHR_GRAVE", "`");
        addSigned("_ASC_LEFTCURLYBRACKET", 123);
        addString("_CHR_LEFTCURLYBRACKET", "{");
        addSigned("_ASC_VERTICALBAR", 124);
        addString("_CHR_VERTICALBAR", "|");
        addSigned("_ASC_RIGHTCURLYBRACKET", 125);
        addString("_CHR_RIGHTCURLYBRACKET", "}");
        addSigned("_ASC_TILDE", 126);
        addString("_CHR_TILDE", "~");
        addSigned("_ERR_ILLEGAL_IN_DIRECT_MODE", 12);
        addSigned("_ERR_OUT_OF_STRING_SPACE", 14);
        addSigned("_ERR_STRING_FORMULA_TOO_COMPLEX", 16);
        addSigned("_ERR_CANNOT_CONTINUE", 17);
        addSigned("_ERR_FUNCTION_NOT_DEFINED", 18);
        addSigned("_ERR_NO_RESUME", 19);
        addSigned("_ERR_RESUME_WITHOUT_ERROR", 20);
        addSigned("_ERR_DEVICE_TIMEOUT", 24);
        addSigned("_ERR_DEVICE_FAULT", 25);
        addSigned("_ERR_FOR_WITHOUT_NEXT", 26);
        addSigned("_ERR_OUT_OF_PAPER", 27);
        addSigned("_ERR_WHILE_WITHOUT_WEND", 29);
        addSigned("_ERR_WEND_WITHOUT_WHILE", 30);
        addSigned("_ERR_DUPLICATE_LABEL", 33);
        addSigned("_ERR_SUBPROGRAM_NOT_DEFINED", 35);
        addSigned("_ERR_ARGUMENT_COUNT_MISMATCH", 37);
        addSigned("_ERR_VARIABLE_REQUIRED", 40);
        addSigned("_ERR_FIELD_OVERFLOW", 50);
        addSigned("_ERR_INTERNAL_ERROR", 51);
        addSigned("_ERR_BAD_FILE_NAME_OR_NUMBER", 52);
        addSigned("_ERR_FILE_NOT_FOUND", 53);
        addSigned("_ERR_BAD_FILE_MODE", 54);
        addSigned("_ERR_FILE_ALREADY_OPEN", 55);
        addSigned("_ERR_FIELD_STATEMENT_ACTIVE", 56);
        addSigned("_ERR_DEVICE_IO_ERROR", 57);
        addSigned("_ERR_FILE_ALREADY_EXISTS", 58);
        addSigned("_ERR_BAD_RECORD_LENGTH", 59);
        addSigned("_ERR_DISK_FULL", 61);
        addSigned("_ERR_INPUT_PAST_END_OF_FILE", 62);
        addSigned("_ERR_BAD_RECORD_NUMBER", 63);
        addSigned("_ERR_BAD_FILE_NAME", 64);
        addSigned("_ERR_TOO_MANY_FILES", 67);
        addSigned("_ERR_DEVICE_UNAVAILABLE", 68);
        addSigned("_ERR_COMMUNICATION_BUFFER_OVERFLOW", 69);
        addSigned("_ERR_PERMISSION_DENIED", 70);
        addSigned("_ERR_DISK_NOT_READY", 71);
        addSigned("_ERR_DISK_MEDIA_ERROR", 72);
        addSigned("_ERR_FEATURE_UNAVAILABLE", 73);
        addSigned("_ERR_RENAME_ACROSS_DISKS", 74);
        addSigned("_ERR_PATH_FILE_ACCESS_ERROR", 75);
        addSigned("_ERR_PATH_NOT_FOUND", 76);

        // OpenGL constants (first whitelist).
#include "gl_constants.inc"

        return map;
    }

    inline const std::unordered_map<std::string, BuiltinConstantDef> &GetBuiltinConstants() {
        static const std::unordered_map<std::string, BuiltinConstantDef> constants = BuildBuiltinConstants();
        return constants;
    }

    inline bool IsBuiltinConstantName(std::string_view name) {
        const auto &constants = GetBuiltinConstants();
        std::string canonical = CanonicalSymbolName(name);
        return constants.find(canonical) != constants.end();
    }

    inline void DeclareBuiltinConstants(SymbolTable &symbols) {
        Scope *root = symbols.RootScope();
        if (!root) {
            return;
        }

        for (const auto &[name, def] : GetBuiltinConstants()) {
            if (root->LookupLocal(name)) {
                continue;
            }

            Symbol symbol(SymbolKind::Constant, name, def.type, SourceLocation{"__builtin__/constants", 1, 1});
            switch (def.valueKind) {
            case BuiltinConstantDef::ValueKind::String:
                symbol.constIsStr = true;
                symbol.constStr = def.stringValue;
                break;
            case BuiltinConstantDef::ValueKind::Float:
                symbol.constIsFloat = true;
                symbol.constFloat = def.floatValue;
                symbol.constInt = def.intValue;
                break;
            case BuiltinConstantDef::ValueKind::Unsigned:
                symbol.constIsUnsigned = true;
                symbol.constUint = def.uintValue;
                symbol.constInt = static_cast<int64_t>(def.uintValue);
                break;
            case BuiltinConstantDef::ValueKind::Signed:
                symbol.constInt = def.intValue;
                break;
            }

            root->Declare(std::move(symbol));
        }
    }

} // namespace QBC
