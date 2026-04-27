// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

#pragma once

// name_utils.hpp — QB64 identifier name/suffix utilities.
//
// QB64 type-suffix reference (longest-first, must be matched in that order):
//
//   ~&&   _UNSIGNED _INTEGER64   (64-bit unsigned)
//   ~%%   _UNSIGNED _BYTE        (8-bit unsigned)
//   ~&    _UNSIGNED LONG         (32-bit unsigned)
//   ~%    _UNSIGNED INTEGER      (16-bit unsigned)
//   ~`    _UNSIGNED _BIT
//   &&    _INTEGER64             (64-bit signed)
//   %%    _BYTE                  (8-bit signed)
//   ##    _FLOAT                 (80-bit extended)
//   $     STRING
//   !     SINGLE                 (32-bit float)
//   #     DOUBLE                 (64-bit float)
//   &     LONG                   (32-bit signed)
//   %     INTEGER                (16-bit signed)
//   `     _BIT
//
// All compiler pipeline stages (lexer, parser, semantic analyser, code
// generator, symbol table) consume these utilities instead of re-implementing
// suffix logic inline.

#include "type_system.hpp"
#include <array>
#include <memory>
#include <string>
#include <string_view>

namespace QBC {

    // ── Canonical suffix tables ───────────────────────────────────────────────────

    // Strip order: longest-first so multi-char suffixes are matched before their
    // single-char prefixes.  Use when removing a type suffix from an identifier.
    inline constexpr std::array<std::string_view, 14> kQbTypeSuffixes = {"~&&", "~%%", "~&", "~%", "~`", "&&", "%%", "##", "$", "!", "#", "&", "%", "`"};

    // Lookup order: used when retrying symbol lookup by appending each suffix in
    // turn to a stripped base name.
    inline constexpr std::array<std::string_view, 14> kQbLookupSuffixes = {"`", "~`", "%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};

    // ── Suffix predicate ──────────────────────────────────────────────────────────

    // Returns true if `name` ends with any known QB64 type suffix.
    [[nodiscard]] inline bool HasTypeSuffix(std::string_view name) noexcept {
        for (std::string_view suf : kQbTypeSuffixes) {
            if (name.size() >= suf.size() && name.substr(name.size() - suf.size()) == suf) {
                return true;
            }
        }
        return false;
    }

    // ── Suffix strip ─────────────────────────────────────────────────────────────

    // Returns `name` with its longest matching QB64 type suffix removed.
    // If no suffix is present the original view is returned unchanged.
    [[nodiscard]] inline std::string_view StripTypeSuffix(std::string_view name) noexcept {
        for (std::string_view suf : kQbTypeSuffixes) {
            if (name.size() >= suf.size() && name.substr(name.size() - suf.size()) == suf) {
                return name.substr(0, name.size() - suf.size());
            }
        }
        return name;
    }

    // ── Suffix → TypeRef::Kind ────────────────────────────────────────────────────

    // Maps the type suffix found at the end of `name` to the corresponding
    // TypeRef::Kind.  Returns TypeRef::Kind::Unknown when no suffix is present.
    [[nodiscard]] inline TypeRef::Kind TypeKindFromSuffix(std::string_view name) noexcept {
        auto endsWith = [&](std::string_view suf) noexcept -> bool { return name.size() >= suf.size() && name.substr(name.size() - suf.size()) == suf; };
        if (endsWith("~&&")) {
            return TypeRef::Kind::UnsignedInteger64;
        }
        if (endsWith("&&")) {
            return TypeRef::Kind::Integer64;
        }
        if (endsWith("~%%")) {
            return TypeRef::Kind::UnsignedByte;
        }
        if (endsWith("%%")) {
            return TypeRef::Kind::Byte;
        }
        if (endsWith("~%")) {
            return TypeRef::Kind::UnsignedInteger;
        }
        if (endsWith("%")) {
            return TypeRef::Kind::Integer;
        }
        if (endsWith("~&")) {
            return TypeRef::Kind::UnsignedLong;
        }
        if (endsWith("&")) {
            return TypeRef::Kind::Long;
        }
        if (endsWith("##")) {
            return TypeRef::Kind::Float;
        }
        if (endsWith("#")) {
            return TypeRef::Kind::Double;
        }
        if (endsWith("!")) {
            return TypeRef::Kind::Single;
        }
        if (endsWith("$")) {
            return TypeRef::Kind::String;
        }
        if (endsWith("~`")) {
            return TypeRef::Kind::UnsignedBit;
        }
        if (endsWith("`")) {
            return TypeRef::Kind::Bit;
        }
        return TypeRef::Kind::Unknown;
    }

    // ── Suffix → TypeRef (shared_ptr) ────────────────────────────────────────────

    // Maps the type suffix of `name` to the corresponding BuiltinType instance.
    // Returns nullptr when no known suffix is present (caller should fall back to
    // the DEF* table or another default).
    [[nodiscard]] inline std::shared_ptr<TypeRef> TypeRefFromSuffix(std::string_view name) {
        switch (TypeKindFromSuffix(name)) {
        case TypeRef::Kind::UnsignedInteger64:
            return BuiltinType::UnsignedInt64();
        case TypeRef::Kind::Integer64:
            return BuiltinType::Integer64();
        case TypeRef::Kind::UnsignedByte:
            return BuiltinType::UnsignedByte();
        case TypeRef::Kind::Byte:
            return BuiltinType::Byte();
        case TypeRef::Kind::UnsignedInteger:
            return BuiltinType::UnsignedInt();
        case TypeRef::Kind::Integer:
            return BuiltinType::Integer();
        case TypeRef::Kind::UnsignedLong:
            return BuiltinType::UnsignedLong();
        case TypeRef::Kind::Long:
            return BuiltinType::Long();
        case TypeRef::Kind::Float:
            return BuiltinType::Float();
        case TypeRef::Kind::Double:
            return BuiltinType::Double();
        case TypeRef::Kind::Single:
            return BuiltinType::Single();
        case TypeRef::Kind::String:
            return BuiltinType::String();
        default:
            return nullptr;
        }
    }

    // Convenience overload that returns a plain TypeRef (value, not shared_ptr).
    // Kind is set to Single when no suffix is found (safe default for parameter
    // and variable inference where a suffix-less name defaults to the SINGLE type).
    [[nodiscard]] inline TypeRef TypeRefValueFromSuffix(std::string_view name) noexcept {
        TypeRef t;
        t.kind = TypeKindFromSuffix(name);
        if (t.kind == TypeRef::Kind::Unknown) {
            t.kind = TypeRef::Kind::Single;
        }
        return t;
    }

} // namespace QBC
