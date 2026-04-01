#pragma once

// Symbol table — scope-aware symbol resolution for the semantic analyser.
//
// Design notes:
//  - Scoped: each SUB/FUNCTION creates a child scope. Module-level globals
//    live in the root scope. SHARED variables are visible across scopes.
//  - Symbols are keyed by upper-cased name; QB64 is case-insensitive.
//  - A single SymbolTable instance is created per compilation and contains
//    all scopes. The SemanticAnalyzer pushes/pops scopes as it descends.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"
#include "type_system.hpp"
#include "source_location.hpp"

namespace qbx64 {

// ── Symbol kinds ──────────────────────────────────────────────────────────────

enum class SymbolKind : uint8_t {
    Variable,    // scalar variable (DIM / implicit)
    Array,       // array variable (DIM arr(...))
    Constant,    // CONST
    Sub,         // SUB definition or DECLARE SUB
    Function,    // FUNCTION definition or DECLARE FUNCTION
    TypeName,    // TYPE...END TYPE definition
    Label,       // line label / line number
};

// ── Parameter spec (for Sub/Function symbols) ────────────────────────────────

struct ParamSpec {
    std::string              name;
    std::shared_ptr<TypeRef> type;
    bool                     isArray = false;
    bool                     byVal   = false;

    ParamSpec() = default;
    ParamSpec(std::string n, std::shared_ptr<TypeRef> t,
              bool arr = false, bool byv = false)
        : name(std::move(n)), type(std::move(t)), isArray(arr), byVal(byv) {}
};

// ── Symbol record ─────────────────────────────────────────────────────────────

struct Symbol {
    SymbolKind               kind;
    std::string              name;        // canonical upper-cased name
    std::shared_ptr<TypeRef> type;        // nullptr for Subs
    SourceLocation           declaredAt;

    // For Sub/Function
    std::vector<ParamSpec>   params;
    bool                     hasBody     = false;   // true once the body is parsed
    bool                     isExternal  = false;   // DECLARE LIBRARY
    std::string              libName;               // DECLARE LIBRARY "..."
    std::string              aliasName;             // DECLARE ... ALIAS "..."
    bool                     isCdecl     = false;

    // For constants
    // The value is stored as the evaluated expression result:
    int64_t                  constInt    = 0;
    long double              constFloat  = 0.0L;
    std::string              constStr;
    bool                     constIsStr  = false;
    bool                     constIsFloat= false;

    // For variables
    bool                     isShared    = false;
    bool                     isStatic    = false;

    Symbol() = default;
    Symbol(SymbolKind k, std::string n, std::shared_ptr<TypeRef> t,
           SourceLocation loc)
        : kind(k), name(std::move(n)), type(std::move(t)),
          declaredAt(std::move(loc)) {}
};

// ── Scope ─────────────────────────────────────────────────────────────────────

class Scope {
public:
    explicit Scope(std::string name, Scope* parent = nullptr)
        : name_(std::move(name)), parent_(parent) {}

    // Declare a symbol in this scope. Returns false if already declared.
    bool Declare(Symbol symbol);

    // Look up a symbol in this scope only (no parent walk).
    Symbol* LookupLocal(std::string_view name);
    const Symbol* LookupLocal(std::string_view name) const;

    // Look up a symbol walking up the scope chain.
    Symbol* Lookup(std::string_view name);
    const Symbol* Lookup(std::string_view name) const;

    Scope*       Parent()       { return parent_; }
    const Scope* Parent() const { return parent_; }
    const std::string& Name() const { return name_; }

    std::vector<const Symbol*> AllSymbols() const;

private:
    std::string                             name_;
    Scope*                                  parent_ = nullptr;
    std::unordered_map<std::string, Symbol> symbols_;
};

// ── SymbolTable ───────────────────────────────────────────────────────────────

class SymbolTable {
public:
    SymbolTable();

    // Push a new scope (e.g. when entering a SUB/FUNCTION body).
    // Returns a pointer to the new scope.
    Scope* PushScope(std::string name);

    // Pop the current scope (must be paired with PushScope).
    void PopScope();

    // Current active scope.
    Scope*       CurrentScope();
    const Scope* CurrentScope() const;

    // Module-level (root) scope.
    Scope*       RootScope();
    const Scope* RootScope() const;

    // Declare a symbol in the current scope.
    bool Declare(Symbol symbol);

    // Look up a symbol in the current scope chain.
    Symbol* Lookup(std::string_view name);
    const Symbol* Lookup(std::string_view name) const;

    // Look up a sub/function by name (searches root scope only for global decls).
    Symbol* LookupSubOrFunction(std::string_view name);

    // Declare a SHARED variable: visible in the current scope, backed by root.
    bool DeclareShared(Symbol symbol);

private:
    std::unique_ptr<Scope>        root_;
    std::vector<Scope*>           scopeStack_;  // stack[0] = root
};

} // namespace qbx64
