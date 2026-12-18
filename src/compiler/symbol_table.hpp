// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// Symbol table — scope-aware symbol resolution for the semantic analyser.
//
// Design notes:
//  - Scoped: each SUB/FUNCTION creates a child scope. Module-level globals
//    live in the root scope. SHARED variables are visible across scopes.
//  - Symbols are keyed by upper-cased name; QB64 is case-insensitive.
//  - A single SymbolTable instance is created per compilation and contains
//    all scopes. The SemanticAnalyzer pushes/pops scopes as it descends.

#include "ast.hpp"
#include "source_location.hpp"
#include "type_system.hpp"
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace QBC {

    inline std::string CanonicalSymbolName(std::string_view name) {
        std::string out = QBX::String::ToUpper(name);
        return out;
    }

    // ── Symbol kinds ──────────────────────────────────────────────────────────────

    enum class SymbolKind : uint8_t {
        Variable, // scalar variable (DIM / implicit)
        Array,    // array variable (DIM arr(...))
        Constant, // CONST
        Sub,      // SUB definition or DECLARE SUB
        Function, // FUNCTION definition or DECLARE FUNCTION
        TypeName, // TYPE...END TYPE definition
        Label,    // line label / line number
    };

    // ── Parameter spec (for Sub/Function symbols) ────────────────────────────────

    struct ParamSpec {
        std::string name;
        std::shared_ptr<TypeRef> type;
        bool isArray = false;
        bool byVal = false;
        bool isConst = false;
        bool hasDefault = false;
        // True when the default expression was explicitly wrapped in parentheses.
        // A parenthesised default is treated as an intentional value copy, so no
        // BYREF temporary warning is emitted when the parameter is omitted.
        bool defaultParenthesized = false;
        // For array parameters, the number of dimensions declared between the
        // parentheses (e.g. 2 for a(,)). 0 means the dimension count is open and
        // will be inferred from usage; non-array parameters also use 0.
        int32_t arrayDimensions = 0;
        // The default value expression, when present. Owned by the AST ParamDecl,
        // but shared with the symbol so omitted arguments can be evaluated at
        // call sites even when the declaration supplies the default.
        std::shared_ptr<Expr> defaultValue;

        ParamSpec() = default;

        ParamSpec(std::string n, std::shared_ptr<TypeRef> t, bool arr = false, bool byv = false, bool isConstParam = false, bool hasDef = false,
                  bool defaultParen = false, int32_t arrDims = 0, std::shared_ptr<Expr> defValue = nullptr)
            : name(std::move(n)), type(std::move(t)), isArray(arr), byVal(byv), isConst(isConstParam), hasDefault(hasDef), defaultParenthesized(defaultParen),
              arrayDimensions(arrDims), defaultValue(std::move(defValue)) {}
    };

    // ── Symbol record ─────────────────────────────────────────────────────────────

    struct CommonSlot {
        std::string block;
        std::size_t position;
        std::size_t localIndex;
        SourceLocation location;
    };

    struct Symbol {
        SymbolKind kind;
        std::string name;              // canonical upper-cased name
        std::string originalName;      // original-case identifier as written in source (for external C symbol lookup)
        std::shared_ptr<TypeRef> type; // nullptr for Subs
        SourceLocation declaredAt;
        std::optional<CommonSlot> commonSlot;

        // For Sub/Function
        std::vector<ParamSpec> params;
        bool hasBody = false;      // true once the body is parsed
        bool isPrototype = false;  // true for hoisted SUB/FUNCTION placeholders before analysis
        bool isDefFn = false;      // true if this Function symbol came from a DEF FN definition
        bool isExternal = false;   // DECLARE LIBRARY
        bool isReferenced = false; // procedure is called or referenced
        std::string libName;       // DECLARE LIBRARY "..."
        std::string aliasName;     // DECLARE ... ALIAS "..."
        bool isCdecl = false;
        bool isStaticLib = false;     // DECLARE STATIC LIBRARY
        bool isDynamicLib = false;    // DECLARE DYNAMIC LIBRARY
        bool isCustomTypeLib = false; // DECLARE CUSTOMTYPE LIBRARY
        bool isLibraryBlock = false;  // declaration came from inside a DECLARE LIBRARY block
        bool returnByRef = false;

        // For constants
        // The value is stored as the evaluated expression result:
        int64_t constInt = 0;
        uint64_t constUint = 0; // Separate unsigned value (like QB64-PE)
        long double constFloat = 0.0L;
        std::string constStr;
        bool constIsStr = false;
        bool constIsFloat = false;
        bool constIsUnsigned = false; // Track if this is an unsigned constant

        // For variables
        bool isShared = false;
        bool isStatic = false;
        bool isDynamic = false;  // true for REDIM-declared arrays (ERASE deallocates)
        bool isImplicit = false; // true for arrays/variables created by first use
        bool isConst = false;    // true for CONST parameters (cannot be assigned)

        Symbol() = default;

        Symbol(SymbolKind k, std::string n, std::shared_ptr<TypeRef> t, SourceLocation loc)
            : kind(k), name(std::move(n)), type(std::move(t)), declaredAt(std::move(loc)) {}
    };

    // ── Scope ─────────────────────────────────────────────────────────────────────

    class Scope {
      public:
        explicit Scope(std::string name, Scope *parent = nullptr) : name(std::move(name)), parent(parent) {}

        // Declare a symbol in this scope. Returns false if already declared.
        bool Declare(Symbol symbol);

        // Look up a symbol in this scope only (no parent walk).
        Symbol *LookupLocal(std::string_view name);
        Symbol *LookupLocal(std::string_view name, SymbolKind kind);
        [[nodiscard]] const Symbol *LookupLocal(std::string_view name) const;
        [[nodiscard]] const Symbol *LookupLocal(std::string_view name, SymbolKind kind) const;

        // Look up a symbol walking up the scope chain.
        Symbol *Lookup(std::string_view name);
        Symbol *Lookup(std::string_view name, SymbolKind kind);
        [[nodiscard]] const Symbol *Lookup(std::string_view name) const;
        [[nodiscard]] const Symbol *Lookup(std::string_view name, SymbolKind kind) const;

        Scope *Parent() {
            return parent;
        }

        [[nodiscard]] const Scope *Parent() const {
            return parent;
        }

        [[nodiscard]] const std::string &Name() const {
            return name;
        }

        void Dump(int indent = 0) const;

        [[nodiscard]] std::vector<const Symbol *> AllSymbols() const;

      private:
        std::string name;
        Scope *parent = nullptr;
        std::unordered_map<std::string, std::vector<Symbol>> symbols;

        static Symbol *PickBest(std::vector<Symbol> &vec);
        [[nodiscard]] static const Symbol *PickBest(const std::vector<Symbol> &vec);
    };

    // ── SymbolTable ───────────────────────────────────────────────────────────────

    class SymbolTable {
      public:
        SymbolTable();

        // Push a new scope (e.g. when entering a SUB/FUNCTION body).
        // Returns a pointer to the new scope.
        Scope *PushScope(std::string name);

        // Re-enter an analyzed scope for code generation.
        void PushScope(Scope &scope);

        // Pop the current scope (must be paired with PushScope).
        void PopScope();

        // Current active scope.
        Scope *CurrentScope();
        [[nodiscard]] const Scope *CurrentScope() const;

        // Module-level (root) scope.
        Scope *RootScope();
        [[nodiscard]] const Scope *RootScope() const;

        // Declare a symbol in the current scope.
        bool Declare(Symbol symbol);

        // Look up a symbol in the current scope chain.
        Symbol *Lookup(std::string_view name);
        Symbol *Lookup(std::string_view name, SymbolKind kind);
        [[nodiscard]] const Symbol *Lookup(std::string_view name) const;
        [[nodiscard]] const Symbol *Lookup(std::string_view name, SymbolKind kind) const;

        // Look up a sub/function by name (searches root scope only for global decls).
        // In expression contexts the Function symbol is preferred; in statement
        // contexts the Sub symbol is preferred, unless no Sub exists.
        Symbol *LookupSubOrFunction(std::string_view name, bool preferSub = false);

        // Declare a SHARED variable: visible in the current scope, backed by root.
        bool DeclareShared(Symbol symbol);

        void Dump() const;

      private:
        std::unique_ptr<Scope> root;
        std::vector<std::unique_ptr<Scope>> ownedScopes;
        std::vector<Scope *> scopeStack; // stack[0] = root
    };
} // namespace QBC

namespace QBC {

    inline Symbol *Scope::PickBest(std::vector<Symbol> &vec) {
        static constexpr SymbolKind kPriority[] = {SymbolKind::Variable, SymbolKind::Constant, SymbolKind::Array, SymbolKind::Function,
                                                   SymbolKind::Sub,      SymbolKind::TypeName, SymbolKind::Label};
        for (SymbolKind kind : kPriority) {
            for (auto &s : vec) {
                if (s.kind == kind) {
                    return &s;
                }
            }
        }
        return vec.empty() ? nullptr : &vec.front();
    }

    inline const Symbol *Scope::PickBest(const std::vector<Symbol> &vec) {
        static constexpr SymbolKind kPriority[] = {SymbolKind::Variable, SymbolKind::Constant, SymbolKind::Array, SymbolKind::Function,
                                                   SymbolKind::Sub,      SymbolKind::TypeName, SymbolKind::Label};
        for (SymbolKind kind : kPriority) {
            for (const auto &s : vec) {
                if (s.kind == kind) {
                    return &s;
                }
            }
        }
        return vec.empty() ? nullptr : &vec.front();
    }

    inline bool Scope::Declare(Symbol symbol) {
        symbol.name = CanonicalSymbolName(symbol.name);
        auto &vec = symbols[symbol.name];
        for (auto &s : vec) {
            if (s.kind == symbol.kind) {
                return false;
            }
        }
        vec.push_back(std::move(symbol));
        return true;
    }

    inline Symbol *Scope::LookupLocal(std::string_view name) {
        auto it = symbols.find(CanonicalSymbolName(name));
        return it == symbols.end() ? nullptr : PickBest(it->second);
    }

    inline Symbol *Scope::LookupLocal(std::string_view name, SymbolKind kind) {
        auto it = symbols.find(CanonicalSymbolName(name));
        if (it == symbols.end()) {
            return nullptr;
        }
        for (auto &s : it->second) {
            if (s.kind == kind) {
                return &s;
            }
        }
        return nullptr;
    }

    inline const Symbol *Scope::LookupLocal(std::string_view name) const {
        auto it = symbols.find(CanonicalSymbolName(name));
        return it == symbols.end() ? nullptr : PickBest(it->second);
    }

    inline const Symbol *Scope::LookupLocal(std::string_view name, SymbolKind kind) const {
        auto it = symbols.find(CanonicalSymbolName(name));
        if (it == symbols.end()) {
            return nullptr;
        }
        for (const auto &s : it->second) {
            if (s.kind == kind) {
                return &s;
            }
        }
        return nullptr;
    }

    inline Symbol *Scope::Lookup(std::string_view name) {
        if (Symbol *local = LookupLocal(name)) {
            return local;
        }
        if (parent) {
            Symbol *pSym = parent->Lookup(name);
            if (pSym) {
                if (pSym->kind == SymbolKind::TypeName || pSym->kind == SymbolKind::Constant || pSym->kind == SymbolKind::Function ||
                    pSym->kind == SymbolKind::Sub || pSym->isShared) {
                    return pSym;
                }
            }
        }
        return nullptr;
    }

    inline Symbol *Scope::Lookup(std::string_view name, SymbolKind kind) {
        if (Symbol *local = LookupLocal(name, kind)) {
            return local;
        }
        if (parent) {
            Symbol *pSym = parent->Lookup(name, kind);
            if (pSym) {
                if (pSym->kind == SymbolKind::TypeName || pSym->kind == SymbolKind::Constant || pSym->kind == SymbolKind::Function ||
                    pSym->kind == SymbolKind::Sub || pSym->isShared) {
                    return pSym;
                }
            }
        }
        return nullptr;
    }

    inline const Symbol *Scope::Lookup(std::string_view name) const {
        if (const Symbol *local = LookupLocal(name)) {
            return local;
        }
        if (parent) {
            const Symbol *pSym = parent->Lookup(name);
            if (pSym) {
                if (pSym->kind == SymbolKind::TypeName || pSym->kind == SymbolKind::Constant || pSym->kind == SymbolKind::Function ||
                    pSym->kind == SymbolKind::Sub || pSym->isShared) {
                    return pSym;
                }
            }
        }
        return nullptr;
    }

    inline const Symbol *Scope::Lookup(std::string_view name, SymbolKind kind) const {
        if (const Symbol *local = LookupLocal(name, kind)) {
            return local;
        }
        if (parent) {
            const Symbol *pSym = parent->Lookup(name, kind);
            if (pSym) {
                if (pSym->kind == SymbolKind::TypeName || pSym->kind == SymbolKind::Constant || pSym->kind == SymbolKind::Function ||
                    pSym->kind == SymbolKind::Sub || pSym->isShared) {
                    return pSym;
                }
            }
        }
        return nullptr;
    }

    inline std::vector<const Symbol *> Scope::AllSymbols() const {
        std::vector<const Symbol *> out;
        for (const auto &[name, vec] : symbols) {
            (void)name;
            for (const auto &s : vec) {
                out.push_back(&s);
            }
        }
        return out;
    }

    inline SymbolTable::SymbolTable() {
        root = std::make_unique<Scope>("module", nullptr);
        scopeStack.push_back(root.get());
    }

    inline Scope *SymbolTable::PushScope(std::string name) {
        Scope *parent = CurrentScope();
        auto child = std::make_unique<Scope>(std::move(name), parent);
        Scope *raw = child.get();
        ownedScopes.push_back(std::move(child));
        PushScope(*raw);
        return raw;
    }

    inline void SymbolTable::PushScope(Scope &scope) {
        scopeStack.push_back(&scope);
    }

    inline void SymbolTable::PopScope() {
        if (scopeStack.size() > 1) {
            scopeStack.pop_back();
        }
    }

    inline Scope *SymbolTable::CurrentScope() {
        return scopeStack.empty() ? nullptr : scopeStack.back();
    }

    inline const Scope *SymbolTable::CurrentScope() const {
        return scopeStack.empty() ? nullptr : scopeStack.back();
    }

    inline Scope *SymbolTable::RootScope() {
        return root.get();
    }

    inline const Scope *SymbolTable::RootScope() const {
        return root.get();
    }

    inline bool SymbolTable::Declare(Symbol symbol) {
        return CurrentScope() ? CurrentScope()->Declare(std::move(symbol)) : false;
    }

    inline Symbol *SymbolTable::Lookup(std::string_view name) {
        return CurrentScope() ? CurrentScope()->Lookup(name) : nullptr;
    }

    inline Symbol *SymbolTable::Lookup(std::string_view name, SymbolKind kind) {
        return CurrentScope() ? CurrentScope()->Lookup(name, kind) : nullptr;
    }

    inline const Symbol *SymbolTable::Lookup(std::string_view name) const {
        return CurrentScope() ? CurrentScope()->Lookup(name) : nullptr;
    }

    inline const Symbol *SymbolTable::Lookup(std::string_view name, SymbolKind kind) const {
        return CurrentScope() ? CurrentScope()->Lookup(name, kind) : nullptr;
    }

    inline Symbol *SymbolTable::LookupSubOrFunction(std::string_view name, bool preferSub) {
        auto tryLookup = [&](std::string_view candidate) -> Symbol * {
            Symbol *subSymbol = RootScope() ? RootScope()->LookupLocal(candidate, SymbolKind::Sub) : nullptr;
            Symbol *fnSymbol = RootScope() ? RootScope()->LookupLocal(candidate, SymbolKind::Function) : nullptr;
            if (preferSub) {
                if (subSymbol) {
                    return subSymbol;
                }
                return fnSymbol;
            }
            if (fnSymbol) {
                return fnSymbol;
            }
            return subSymbol;
        };

        if (Symbol *symbol = tryLookup(name)) {
            return symbol;
        }

        std::string baseName(StripTypeSuffix(name));
        if (Symbol *symbol = tryLookup(baseName)) {
            return symbol;
        }

        for (std::string_view suffix : kQbLookupSuffixes) {
            std::string candidate = baseName + std::string(suffix);
            if (Symbol *symbol = tryLookup(candidate)) {
                return symbol;
            }
        }

        return nullptr;
    }

    inline bool SymbolTable::DeclareShared(Symbol symbol) {
        symbol.isShared = true;
        if (!RootScope()->Declare(symbol)) {
            return false;
        }
        return CurrentScope() == RootScope() || CurrentScope()->Declare(std::move(symbol));
    }

    inline void Scope::Dump(int indent) const {
        auto printIndent = [indent]() {
            for (int i = 0; i < indent; ++i)
                std::printf("  ");
        };
        printIndent();
        std::printf("Scope: %s\n", name.c_str());
        auto all = AllSymbols();
        for (const auto *sym : all) {
            printIndent();
            std::printf("  [%d] %s", static_cast<int>(sym->kind), sym->name.c_str());
            if (sym->type) {
                std::printf(" (TypeKind: %d)", static_cast<int>(sym->type->kind));
            }
            if (sym->isShared)
                std::printf(" SHARED");
            if (sym->isStatic)
                std::printf(" STATIC");
            std::printf("\n");
        }
    }

    inline void SymbolTable::Dump() const {
        std::printf("--- Symbol Table Dump ---\n");
        root->Dump(0);
        for (const auto &s : ownedScopes) {
            if (s.get() != root.get()) {
                s->Dump(0);
            }
        }
    }
} // namespace QBC
