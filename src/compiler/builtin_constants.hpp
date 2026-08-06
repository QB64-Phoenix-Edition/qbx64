// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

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
        addString("_CHR_NUL", "\0");
#ifdef _WIN32
        addString("_STR_NAT_EOL", "\r\n");
#else
        addString("_STR_NAT_EOL", "\n");
#endif

        addFloat("_E", 2.71828182845904523536L, BuiltinType::Double());
        addFloat("_E##", 2.71828182845904523536L, BuiltinType::Double());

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

        return map;
    }

    inline const std::unordered_map<std::string, BuiltinConstantDef> &GetBuiltinConstants() {
        static const std::unordered_map<std::string, BuiltinConstantDef> constants = BuildBuiltinConstants();
        return constants;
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
