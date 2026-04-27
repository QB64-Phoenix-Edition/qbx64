// QBX64 Compiler
// Copyright (c) 2026 Samuel Gomes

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
#include <cctype>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace QBC {

    inline std::string CanonicalSymbolName_(std::string_view name) {
        std::string out(name);
        for (char &ch : out) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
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
        bool hasDefault = false;

        ParamSpec() = default;

        ParamSpec(std::string n, std::shared_ptr<TypeRef> t, bool arr = false, bool byv = false, bool hasDef = false)
            : name(std::move(n)), type(std::move(t)), isArray(arr), byVal(byv), hasDefault(hasDef) {}
    };

    // ── Symbol record ─────────────────────────────────────────────────────────────

    struct Symbol {
        SymbolKind kind;
        std::string name;              // canonical upper-cased name
        std::shared_ptr<TypeRef> type; // nullptr for Subs
        SourceLocation declaredAt;

        // For Sub/Function
        std::vector<ParamSpec> params;
        bool hasBody = false;    // true once the body is parsed
        bool isExternal = false; // DECLARE LIBRARY
        std::string libName;     // DECLARE LIBRARY "..."
        std::string aliasName;   // DECLARE ... ALIAS "..."
        bool isCdecl = false;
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
        bool isDynamic = false; // true for REDIM-declared arrays (ERASE deallocates)

        Symbol() = default;

        Symbol(SymbolKind k, std::string n, std::shared_ptr<TypeRef> t, SourceLocation loc)
            : kind(k), name(std::move(n)), type(std::move(t)), declaredAt(std::move(loc)) {}
    };

    // ── Scope ─────────────────────────────────────────────────────────────────────

    class Scope {
      public:
        explicit Scope(std::string name, Scope *parent = nullptr) : name_(std::move(name)), parent_(parent) {}

        // Declare a symbol in this scope. Returns false if already declared.
        bool Declare(Symbol symbol);

        // Look up a symbol in this scope only (no parent walk).
        Symbol *LookupLocal(std::string_view name);
        const Symbol *LookupLocal(std::string_view name) const;

        // Look up a symbol walking up the scope chain.
        Symbol *Lookup(std::string_view name);
        const Symbol *Lookup(std::string_view name) const;

        Scope *Parent() {
            return parent_;
        }

        const Scope *Parent() const {
            return parent_;
        }

        const std::string &Name() const {
            return name_;
        }

        std::vector<const Symbol *> AllSymbols() const;

      private:
        std::string name_;
        Scope *parent_ = nullptr;
        std::unordered_map<std::string, Symbol> symbols_;
    };

    // ── SymbolTable ───────────────────────────────────────────────────────────────

    class SymbolTable {
      public:
        SymbolTable();

        // Push a new scope (e.g. when entering a SUB/FUNCTION body).
        // Returns a pointer to the new scope.
        Scope *PushScope(std::string name);

        // Pop the current scope (must be paired with PushScope).
        void PopScope();

        // Current active scope.
        Scope *CurrentScope();
        const Scope *CurrentScope() const;

        // Module-level (root) scope.
        Scope *RootScope();
        const Scope *RootScope() const;

        // Declare a symbol in the current scope.
        bool Declare(Symbol symbol);

        // Look up a symbol in the current scope chain.
        Symbol *Lookup(std::string_view name);
        const Symbol *Lookup(std::string_view name) const;

        // Look up a sub/function by name (searches root scope only for global decls).
        Symbol *LookupSubOrFunction(std::string_view name);

        // Declare a SHARED variable: visible in the current scope, backed by root.
        bool DeclareShared(Symbol symbol);

      private:
        std::unique_ptr<Scope> root_;
        std::vector<std::unique_ptr<Scope>> ownedScopes_;
        std::vector<Scope *> scopeStack_; // stack[0] = root
    };

} // namespace QBC

namespace QBC {

    inline bool Scope::Declare(Symbol symbol) {
        symbol.name = CanonicalSymbolName_(symbol.name);
        auto [it, inserted] = symbols_.emplace(symbol.name, std::move(symbol));
        return inserted;
    }

    inline Symbol *Scope::LookupLocal(std::string_view name) {
        auto it = symbols_.find(CanonicalSymbolName_(name));
        return it == symbols_.end() ? nullptr : &it->second;
    }

    inline const Symbol *Scope::LookupLocal(std::string_view name) const {
        auto it = symbols_.find(CanonicalSymbolName_(name));
        return it == symbols_.end() ? nullptr : &it->second;
    }

    inline Symbol *Scope::Lookup(std::string_view name) {
        if (Symbol *local = LookupLocal(name)) {
            return local;
        }
        return parent_ ? parent_->Lookup(name) : nullptr;
    }

    inline const Symbol *Scope::Lookup(std::string_view name) const {
        if (const Symbol *local = LookupLocal(name)) {
            return local;
        }
        return parent_ ? parent_->Lookup(name) : nullptr;
    }

    inline std::vector<const Symbol *> Scope::AllSymbols() const {
        std::vector<const Symbol *> out;
        out.reserve(symbols_.size());
        for (const auto &[name, symbol] : symbols_) {
            (void)name;
            out.push_back(&symbol);
        }
        return out;
    }

    inline SymbolTable::SymbolTable() {
        root_ = std::make_unique<Scope>("module", nullptr);
        scopeStack_.push_back(root_.get());
    }

    inline Scope *SymbolTable::PushScope(std::string name) {
        Scope *parent = CurrentScope();
        auto child = std::make_unique<Scope>(std::move(name), parent);
        Scope *raw = child.get();
        ownedScopes_.push_back(std::move(child));
        scopeStack_.push_back(raw);
        return raw;
    }

    inline void SymbolTable::PopScope() {
        if (scopeStack_.size() > 1) {
            scopeStack_.pop_back();
        }
    }

    inline Scope *SymbolTable::CurrentScope() {
        return scopeStack_.empty() ? nullptr : scopeStack_.back();
    }

    inline const Scope *SymbolTable::CurrentScope() const {
        return scopeStack_.empty() ? nullptr : scopeStack_.back();
    }

    inline Scope *SymbolTable::RootScope() {
        return root_.get();
    }

    inline const Scope *SymbolTable::RootScope() const {
        return root_.get();
    }

    inline bool SymbolTable::Declare(Symbol symbol) {
        return CurrentScope() ? CurrentScope()->Declare(std::move(symbol)) : false;
    }

    inline Symbol *SymbolTable::Lookup(std::string_view name) {
        return CurrentScope() ? CurrentScope()->Lookup(name) : nullptr;
    }

    inline const Symbol *SymbolTable::Lookup(std::string_view name) const {
        return CurrentScope() ? CurrentScope()->Lookup(name) : nullptr;
    }

    inline Symbol *SymbolTable::LookupSubOrFunction(std::string_view name) {
        Symbol *symbol = RootScope() ? RootScope()->LookupLocal(name) : nullptr;
        auto isProc = [](Symbol *s) { return s && (s->kind == SymbolKind::Sub || s->kind == SymbolKind::Function); };

        if (isProc(symbol)) {
            return symbol;
        }

        std::string baseName(name);
        auto endsWith = [&](std::string_view suffix) {
            return baseName.size() >= suffix.size() && baseName.compare(baseName.size() - suffix.size(), suffix.size(), suffix) == 0;
        };
        static const char *kTypedSuffixes[] = {"~&&", "~%%", "~&", "~%", "&&", "%%", "##", "$", "!", "#", "&", "%"};
        for (const char *suffix : kTypedSuffixes) {
            if (endsWith(suffix)) {
                baseName.resize(baseName.size() - std::char_traits<char>::length(suffix));
                break;
            }
        }

        symbol = RootScope() ? RootScope()->LookupLocal(baseName) : nullptr;
        if (isProc(symbol)) {
            return symbol;
        }

        static const char *kLookupSuffixes[] = {"%%", "~%%", "%", "~%", "&&", "~&&", "&", "~&", "!", "##", "#", "$"};
        for (const char *suffix : kLookupSuffixes) {
            std::string candidate = baseName + suffix;
            symbol = RootScope() ? RootScope()->LookupLocal(candidate) : nullptr;
            if (isProc(symbol)) {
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

} // namespace QBC
