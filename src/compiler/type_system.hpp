#pragma once

// Type system — canonical type representations used by all compiler stages.
//
// Design notes:
//  - Types are interned: identical type descriptions share the same TypeInfo
//    object. Use TypeSystem::Intern() to obtain a TypeRef.
//  - Maps directly onto QB64-PE's type model (see og/qb64pe source and
//    qbc/src/types.hh for reference) while using our naming conventions.
//  - TypeRef (defined in ast.hpp) is the lightweight handle. TypeInfo is the
//    full backing record; callers rarely need the full record.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"   // TypeRef definition lives in ast.hpp

namespace qbx64 {

// ── Canonical type singletons ─────────────────────────────────────────────────

// Obtain well-known type references directly. These are constructed once at
// TypeSystem::Init() and returned cheaply thereafter.
namespace BuiltinType {
    inline std::shared_ptr<TypeRef> Integer();      // 16-bit INTEGER
    inline std::shared_ptr<TypeRef> Long();         // 32-bit LONG
    inline std::shared_ptr<TypeRef> Integer64();    // 64-bit _INTEGER64
    inline std::shared_ptr<TypeRef> Single();       // 32-bit SINGLE
    inline std::shared_ptr<TypeRef> Double();       // 64-bit DOUBLE
    inline std::shared_ptr<TypeRef> Float();        // 80-bit _FLOAT
    inline std::shared_ptr<TypeRef> String();       // variable-length STRING
    inline std::shared_ptr<TypeRef> Byte();         // _BYTE
    inline std::shared_ptr<TypeRef> UnsignedByte(); // _UNSIGNED _BYTE
    inline std::shared_ptr<TypeRef> UnsignedInt();
    inline std::shared_ptr<TypeRef> UnsignedLong();
    inline std::shared_ptr<TypeRef> UnsignedInt64();
    inline std::shared_ptr<TypeRef> Offset();       // _OFFSET
    inline std::shared_ptr<TypeRef> UnsignedOff();  // _UNSIGNED _OFFSET
    inline std::shared_ptr<TypeRef> Bit();          // _BIT
} // namespace BuiltinType

// ── Default type resolution (DEF INT / DEF SNG / etc.) ────────────────────────

// A DefaultTypeTable maps the 26 letters A-Z to a default type.
// Initialised to SINGLE for all letters (QB64-PE default).
// Modified by DEFINT, DEFLNG, DEFDBL, DEFSNG, DEFSTR statements.
struct DefaultTypeTable {
    std::shared_ptr<TypeRef> table[26];

    DefaultTypeTable();

    // Returns the default type for an identifier starting with 'letter' (A-Z).
    std::shared_ptr<TypeRef> For(char letter) const;
    void SetRange(char first, char last, std::shared_ptr<TypeRef> type);
};

// ── User-defined type registry ────────────────────────────────────────────────

struct UserTypeField {
    std::string              name;
    std::shared_ptr<TypeRef> type;
    uint32_t                 offset = 0;  // Byte offset within the struct
};

struct UserTypeInfo {
    std::string                    name;
    std::vector<UserTypeField>     fields;
    uint32_t                       size = 0;  // Total size in bytes (computed)

    const UserTypeField* FindField(std::string_view fname) const;
};

// ── TypeSystem ────────────────────────────────────────────────────────────────

// Central registry for all types encountered/declared in the program.
// Created once per compilation; passed by reference to all stages.
class TypeSystem {
public:
    TypeSystem();

    // Intern a TypeRef, returning a shared_ptr to the canonical copy.
    std::shared_ptr<TypeRef> Intern(const TypeRef& ref);

    // Register a user-defined TYPE.
    void RegisterUserType(UserTypeInfo info);

    // Look up a user-defined TYPE by name (upper-cased).
    const UserTypeInfo* FindUserType(std::string_view name) const;

    // Convenience: build an array TypeRef wrapping an element TypeRef.
    std::shared_ptr<TypeRef> MakeArray(std::shared_ptr<TypeRef> elemType,
                                       std::vector<TypeRef::Dimension> dims);

    // Infer the type of a literal token value.
    std::shared_ptr<TypeRef> TypeOfLiteral(const Token& tok) const;

    // Determine the result type of a binary operation, or nullptr if invalid.
    std::shared_ptr<TypeRef> BinaryResultType(const TypeRef& left,
                                               TokenKind op,
                                               const TypeRef& right) const;

    // Determine the result type of a unary operation, or nullptr if invalid.
    std::shared_ptr<TypeRef> UnaryResultType(TokenKind op,
                                              const TypeRef& operand) const;

    // Is an implicit conversion from 'from' to 'to' allowed?
    bool IsConvertible(const TypeRef& from, const TypeRef& to) const;

    // Numeric rank: used for implicit widening in mixed-mode arithmetic.
    int NumericRank(const TypeRef& type) const;

private:
    std::unordered_map<std::string, UserTypeInfo>          userTypes_;
    std::vector<std::shared_ptr<TypeRef>>                  interned_;

    std::string               TypeKey_(const TypeRef& ref) const;
};

} // namespace qbx64
