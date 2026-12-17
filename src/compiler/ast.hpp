// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

// AST — abstract syntax tree for the QBX64 compiler.
//
// Design choices:
//  - Two parallel hierarchies: Expr (expressions) and Stmt (statements).
//  - Virtual dispatch via abstract base classes; each concrete node is a
//    separate struct/class so visitors can switch on runtime type cleanly.
//  - Ownership: all nodes are heap-allocated and owned via unique_ptr.
//  - Source locations are stored on every node for precise diagnostics and
//    #line directives in generated C++.
//  - Type information (TypeRef) is attached to each expression node by the
//    semantic analyzer; it is nullptr until that pass runs.

#include "source_location.hpp"
#include "token.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace QBC {

    // Forward declarations so types can reference each other.
    class Scope;
    struct TypeRef;
    struct Expr;
    struct Stmt;

    using ExprPtr = std::unique_ptr<Expr>;
    using StmtPtr = std::unique_ptr<Stmt>;

    // ── Type reference (set by semantic analyser) ─────────────────────────────────

    // A lightweight handle to a resolved type. The full type definition lives in
    // the TypeSystem; here we store just enough for code generation.
    struct TypeRef {
        enum class Kind : uint8_t {
            Unknown,
            Integer,      // 16-bit INTEGER / %
            Long,         // 32-bit LONG / &
            Integer64,    // 64-bit _INTEGER64 / &&
            Single,       // 32-bit SINGLE / !
            Double,       // 64-bit DOUBLE / #
            Float,        // 80-bit _FLOAT
            String,       // variable-length STRING / $
            FixedString,  // STRING * n
            Byte,         // _BYTE
            UnsignedByte, // _UNSIGNED _BYTE
            UnsignedInteger,
            UnsignedLong,
            UnsignedInteger64,
            Offset, // _OFFSET
            UnsignedOffset,
            Bit,         // _BIT
            UnsignedBit, // _UNSIGNED _BIT
            Mem,         // _MEM
            UserType,    // TYPE...END TYPE
            Enum,        // _ENUM...END _ENUM
            Array,       // wraps another TypeRef + dimensions
            Any,         // ANY (in procedure declarations)
        };

        Kind kind = Kind::Unknown;
        uint32_t fixedLength = 0;             // For FixedString
        std::string fixedLengthName;          // For STRING * CONST / _BIT * CONST
        std::string userTypeName;             // For UserType
        std::shared_ptr<TypeRef> elementType; // For Array
        bool dynamicArray = false;            // For Array: std::vector storage even when bounds are currently known
        bool commonFixedArray = false;        // Local view of a shared fixed array

        struct Dimension {
            int64_t lower = 0;
            int64_t upper = 0;
        };

        std::vector<Dimension> dimensions; // For Array

        [[nodiscard]] bool IsNumeric() const;
        [[nodiscard]] bool IsString() const;
        [[nodiscard]] bool IsFloatingPoint() const;

        [[nodiscard]] bool IsArray() const {
            return kind == Kind::Array;
        }

        [[nodiscard]] bool IsFixedArray() const {
            // Fixed array: all dimensions have known bounds (not dynamic)
            if (!IsArray() || dynamicArray || dimensions.empty()) {
                return false;
            }
            // If we have valid dimensions with both lower and upper bounds, it's fixed
            for (const auto &dim : dimensions) {
                if (dim.lower > dim.upper && dim.upper < 0) {
                    // Invalid/uninitialized bounds
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] bool IsUserType() const {
            return kind == Kind::UserType;
        }

        [[nodiscard]] bool IsEnum() const {
            return kind == Kind::Enum;
        }

        [[nodiscard]] bool IsAny() const {
            return kind == Kind::Any;
        }

        [[nodiscard]] bool IsInteger() const;
        [[nodiscard]] bool IsUnsigned() const;

        // C++ type name emitted by the code generator for this type.
        [[nodiscard]] std::string CppTypeName(std::string_view arrayElementType = {}) const;

        // BASIC type name (e.g. "INTEGER", "LONG", "STRING") for formatting.
        [[nodiscard]] std::string TypeName() const;
    };

    // ── Expression nodes ──────────────────────────────────────────────────────────

    struct Expr {
        SourceLocation location;
        std::shared_ptr<TypeRef> type; // Filled by SemanticAnalyzer

        // Set by the parser when the expression is wrapped in parentheses.
        // Parenthesized expressions are never modifiable lvalues, so BYREF
        // parameters bound to them receive a temporary copy.
        bool parenthesized = false;

        virtual ~Expr() = default;

        // Visitor-style dispatch helper: returns a string tag for each node kind.
        [[nodiscard]] virtual std::string_view NodeKind() const = 0;
    };

    // ── Literal expressions ───────────────────────────────────────────────────────

    struct IntLiteralExpr final : Expr {
        int64_t value = 0;
        long double numericValue = 0.0L; // Full magnitude before any int64 wrap.
        std::string numericSuffix;       // For type suffixes: "%" for INTEGER, "&" for LONG, etc.
        std::string rawText;             // Original token text (e.g. "&HFF00")

        [[nodiscard]] std::string_view NodeKind() const override {
            return "IntLiteral";
        }
    };

    struct FloatLiteralExpr final : Expr {
        long double value = 0.0L;
        char exponentMarker = 0;   // 'E', 'D', 'F' when literal used explicit exponent flavor
        std::string numericSuffix; // e.g. "!" for SINGLE, "#" for DOUBLE, "##" for _FLOAT
        std::string rawText;       // Original token text, for significant-digit inference

        [[nodiscard]] std::string_view NodeKind() const override {
            return "FloatLiteral";
        }
    };

    struct StringLiteralExpr final : Expr {
        std::string value;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "StringLiteral";
        }
    };

    // ── Variable / function reference ─────────────────────────────────────────────

    struct VariableExpr final : Expr {
        std::string name; // upper-cased
        TokenKind tokenKind = TokenKind::Identifier;
        BuiltinId builtinId = BuiltinId::None;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Variable";
        }
    };

    // ── Unary expression ──────────────────────────────────────────────────────────

    struct UnaryExpr final : Expr {
        TokenKind op;
        ExprPtr operand;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Unary";
        }
    };

    // ── Binary expression ─────────────────────────────────────────────────────────

    struct BinaryExpr final : Expr {
        TokenKind op;
        ExprPtr left;
        ExprPtr right;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Binary";
        }
    };

    // ── Function / built-in call ──────────────────────────────────────────────────

    struct CallExpr final : Expr {
        std::string name; // upper-cased
        std::vector<ExprPtr> args;
        TokenKind tokenKind = TokenKind::Identifier;
        BuiltinId builtinId = BuiltinId::None;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Call";
        }
    };

    // ── Array element access ──────────────────────────────────────────────────────

    struct IndexExpr final : Expr {
        ExprPtr object;   // optional: base expression for member-array access
        std::string name; // array name, upper-cased
        std::vector<ExprPtr> indices;
        bool isDottedCall = false;  // MemberExpr(...) resolved as a dotted function/sub call
        std::string dottedCallName; // fully dotted procedure name when isDottedCall is true

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Index";
        }
    };

    // ── Member access (user-defined type) ─────────────────────────────────────────

    struct MemberExpr final : Expr {
        ExprPtr object;
        std::string member;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Member";
        }
    };

    // ── Type cast (implicit, injected by semantic pass) ───────────────────────────

    struct CastExpr final : Expr {
        ExprPtr inner;
        TypeRef targetType;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Cast";
        }
    };

    // ── Type literal (used by _MEMGET return-value syntax) ────────────────────────

    struct TypeLiteralExpr final : Expr {
        TypeRef typeValue;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "TypeLiteral";
        }
    };

    // ── Initializer List (used for array/UDT initialization like {1, 2, 3}) ───────────

    struct InitializerListExpr final : Expr {
        std::vector<ExprPtr> elements;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "InitializerList";
        }
    };

    // ── Statement nodes ───────────────────────────────────────────────────────────

    struct Stmt {
        SourceLocation location;
        virtual ~Stmt() = default;
        [[nodiscard]] virtual std::string_view NodeKind() const = 0;
    };

    // ── Statement list (used for SUB/FUNCTION bodies, IF branches, etc.) ──────────

    struct BlockStmt final : Stmt {
        std::vector<StmtPtr> body;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Block";
        }
    };

    // ── Assignment (LET x = expr) ────────────────────────────────────────────────

    struct AssignStmt final : Stmt {
        ExprPtr lvalue; // Variable, Index, or Member expr
        ExprPtr rvalue;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Assign";
        }
    };

    // ── DIM / REDIM ───────────────────────────────────────────────────────────────

    struct DimDecl {
        std::string name;
        TypeRef type;

        // For array declarations: list of (lower TO upper) dimension specs
        struct DimSpec {
            std::optional<ExprPtr> lower;
            ExprPtr upper;
            bool unspecified = false; // true for DIM a()
        };

        std::vector<DimSpec> dimensions;
        std::shared_ptr<TypeRef> resolvedType; // Semantic-resolved scalar or array type for code generation.
        std::optional<ExprPtr> initializer;    // DIM x = expr (non-array only)
        bool isShared = false;
        bool isStatic = false;          // STATIC storage-class keyword (static lifetime)
        bool forceFixedArray = false;   // _STATIC array modifier (fixed-size array)
        bool forceDynamicArray = false; // _DYNAMIC array modifier (resizable array)

        // For REDIM obj(indices).member(dims): the full member-access object expression.
        // When set, 'name' is the member field name and 'dimensions' are the new bounds.
        ExprPtr memberObject; // optional; non-null for member-array REDIM
    };

    struct DimStmt final : Stmt {
        std::vector<DimDecl> decls;
        bool isRedim = false;
        bool isPreserve = false;
        bool isRetain = false; // _RETAIN: like _PRESERVE but cannot change dimension count
        std::vector<StmtPtr> inlineAssignments;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Dim";
        }
    };

    struct OptionBaseStmt final : Stmt {
        int32_t base = 0;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "OptionBase";
        }
    };

    struct MetaStmt final : Stmt {
        [[nodiscard]] std::string_view NodeKind() const override {
            return "Meta";
        }
    };

    // ── CONST ────────────────────────────────────────────────────────────────────

    struct ConstStmt final : Stmt {
        std::string name;
        std::optional<TypeRef> declaredType;
        ExprPtr value;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Const";
        }
    };

    // ── IF ... ELSEIF ... ELSE ... END IF ─────────────────────────────────────────

    struct IfBranch {
        ExprPtr condition; // nullptr for the ELSE branch
        StmtPtr body;
    };

    struct IfStmt final : Stmt {
        std::vector<IfBranch> branches; // branches[0] = IF, rest = ELSEIF, last optional (ELSE)
        bool hasSingleLineForm = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "If";
        }
    };

    // ── SELECT CASE ───────────────────────────────────────────────────────────────

    struct CaseClause {
        // Multiple discriminators per CASE are allowed: CASE 1, 3, 5 TO 9
        struct Range {
            ExprPtr low;                    // If high is null: single value
            std::optional<ExprPtr> high;    // Present for "low TO high"
            bool isIs = false;              // True for "CASE IS relop expr"
            TokenKind isOp = TokenKind::Eq; // The relational op for IS
        };

        std::vector<Range> ranges; // empty = CASE ELSE
        StmtPtr body;
    };

    struct SelectStmt final : Stmt {
        ExprPtr testExpr;
        std::vector<CaseClause> cases;
        bool everyCase = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Select";
        }
    };

    // ── DO / LOOP ─────────────────────────────────────────────────────────────────

    struct DoLoopStmt final : Stmt {
        std::optional<ExprPtr> preCondition;  // DO WHILE / DO UNTIL
        std::optional<ExprPtr> postCondition; // LOOP WHILE / LOOP UNTIL
        bool preIsWhile = true;
        bool postIsWhile = true;
        StmtPtr body;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "DoLoop";
        }
    };

    // ── FOR ... NEXT ──────────────────────────────────────────────────────────────

    struct ForStmt final : Stmt {
        std::string var;
        std::shared_ptr<TypeRef> varType; // Resolved loop variable type (set by analysis)
        ExprPtr start;
        ExprPtr limit;
        std::optional<ExprPtr> step;
        StmtPtr body;
        std::optional<Token> nextVar; // Counter name and location after NEXT

        [[nodiscard]] std::string_view NodeKind() const override {
            return "For";
        }
    };

    // ── WHILE ... WEND ────────────────────────────────────────────────────────────

    struct WhileStmt final : Stmt {
        ExprPtr condition;
        StmtPtr body;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "While";
        }
    };

    // ── GOTO / GOSUB / LABEL ──────────────────────────────────────────────────────

    struct LabelStmt final : Stmt {
        std::string label; // Can be a number (e.g., "100") or identifier (e.g., "start")

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Label";
        }
    };

    struct GotoStmt final : Stmt {
        std::string label; // Target label (number or identifier)

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Goto";
        }
    };

    struct OnGotoStmt final : Stmt {
        // ON numericalExpression GOTO label1 [, label2] [, ...]
        // Also used for ON ... GOSUB, which is distinguished by isGosub.
        ExprPtr selector;                 // The numerical expression
        std::vector<std::string> targets; // List of target labels
        bool isGosub = false;             // true for ON ... GOSUB

        [[nodiscard]] std::string_view NodeKind() const override {
            return "OnGoto";
        }
    };

    struct GosubStmt final : Stmt {
        std::string label;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Gosub";
        }
    };

    struct ReturnStmt final : Stmt {
        std::optional<std::string> label; // RETURN label (rarely used)

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Return";
        }
    };

    // ── TIMER statement (TIMER ON/OFF/STOP) ─────────────────────────────────────

    struct TimerStmt final : Stmt {
        enum class Mode { On, Off, Stop, Free };
        Mode mode = Mode::On;
        ExprPtr id;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Timer";
        }
    };

    // ── SIGNAL statement (SIGNAL ON/OFF/STOP or SIGNAL(n) ON/OFF/STOP) ───────────

    struct SignalStmt final : Stmt {
        enum class Mode { On, Off, Stop };
        Mode mode = Mode::On;
        ExprPtr sig; // optional, null for bare SIGNAL ON/OFF/STOP

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Signal";
        }
    };

    // ── SIGNAL statement for raising (SIGNAL sig [, pid]) ─────────────────────────

    struct RaiseSignalStmt final : Stmt {
        ExprPtr sig;
        ExprPtr pid; // optional

        [[nodiscard]] std::string_view NodeKind() const override {
            return "RaiseSignal";
        }
    };

    // ── UEVENT statement (UEVENT ON/OFF/STOP or UEVENT(n) ON/OFF/STOP) ───────────

    struct UEventStmt final : Stmt {
        enum class Mode { On, Off, Stop };
        Mode mode = Mode::On;
        ExprPtr channel; // optional, null for all channels

        [[nodiscard]] std::string_view NodeKind() const override {
            return "UEvent";
        }
    };

    // ── SETUEVENT statement (SETUEVENT [channel]) ───────────────────────────────

    struct SetUEventStmt final : Stmt {
        ExprPtr channel; // optional, null for channel 1

        [[nodiscard]] std::string_view NodeKind() const override {
            return "SetUEvent";
        }
    };

    // ── RUN statement ─────────────────────────────────────────────────────────────

    struct RunStmt final : Stmt {
        std::optional<std::string> lineNumber; // e.g. "100" for RUN 100
        ExprPtr filespec;                      // Expression for RUN filespec$
        ExprPtr commandParams;                 // Expression for RUN filespec$, params$

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Run";
        }
    };

    // ── CHAIN statement ───────────────────────────────────────────────────────────

    struct ChainStmt final : Stmt {
        ExprPtr moduleName;    // Expression for CHAIN moduleName$
        ExprPtr commandParams; // Expression for CHAIN moduleName$, params$

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Chain";
        }
    };

    // ── CALL / SUB invocation ─────────────────────────────────────────────────────

    struct CallStmt final : Stmt {
        std::string name;
        std::vector<ExprPtr> args;
        TokenKind kind = TokenKind::Identifier;
        BuiltinId builtinId = BuiltinId::None;
        uint32_t flags = 0;          // statement-specific flags (e.g. SHELL _DONTWAIT / _HIDE)
        bool isExplicitCall = false; // true when the CALL or CALLS keyword was used; false for bare statement-level invocations
        bool isCalls = false;        // true when the CALLS keyword was used; false for CALL or bare invocations

        [[nodiscard]] std::string_view NodeKind() const override {
            return "CallStmt";
        }
    };

    // ── PRINT / PRINT USING ───────────────────────────────────────────────────────

    struct PrintItem {
        enum class Separator { None, Comma, Semicolon };
        ExprPtr expr; // nullptr for a trailing separator
        Separator sep = Separator::None;
    };

    struct DrawStmt final : Stmt {
        ExprPtr command;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Draw";
        }
    };

    struct LockStmt final : Stmt {
        bool isUnlock;
        ExprPtr fileNumber;
        ExprPtr startRecord;
        ExprPtr endRecord;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Lock";
        }
    };

    struct KeyStmt final : Stmt {
        enum class Action { Set, List, EventState, DisplayOn, DisplayOff };
        Action action;

        ExprPtr n;
        ExprPtr stringExpr;

        enum class State { On, Off, Stop };
        State state;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Key";
        }
    };

    struct OnEventStmt final : Stmt {
        enum class EventType { Key, Timer, Strig, Pen, Play, Com, Signal, UEvent };
        EventType eventType;
        ExprPtr n;
        ExprPtr interval;
        std::string label;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "OnEvent";
        }
    };

    struct PrintStmt final : Stmt {
        bool isLprint = false;
        bool isEcho = false;
        std::optional<ExprPtr> fileNum; // PRINT #n, ...
        bool isUsing = false;
        bool isWrite = false;            // true for WRITE #n, ... / WRITE expr, ...
        std::optional<ExprPtr> usingFmt; // PRINT USING fmt$; ...
        std::vector<PrintItem> items;

        [[nodiscard]] std::string_view NodeKind() const override {
            return isEcho ? "Echo" : "Print";
        }
    };

    // ── INPUT / LINE INPUT ────────────────────────────────────────────────────────

    struct OutStmt final : Stmt {
        ExprPtr port;
        ExprPtr data;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "OutStmt";
        }
    };

    struct InputStmt final : Stmt {
        std::optional<ExprPtr> fileNum;
        std::optional<ExprPtr> prompt;
        bool isLineInput = false;
        bool suppressNewline = false; // INPUT "prompt";
        std::vector<ExprPtr> targets;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Input";
        }
    };

    // ── OPEN / CLOSE ─────────────────────────────────────────────────────────────

    struct LSetStmt final : Stmt {
        ExprPtr target;
        ExprPtr value;
        bool isRset = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return isRset ? "RSet" : "LSet";
        }
    };

    struct MidStmt final : Stmt {
        ExprPtr target;
        ExprPtr start;
        ExprPtr length; // optional, nullptr if omitted
        ExprPtr value;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Mid";
        }
    };

    struct AscStmt final : Stmt {
        ExprPtr target;
        ExprPtr position; // optional, nullptr if omitted (defaults to 1)
        ExprPtr value;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Asc";
        }
    };

    struct FieldStmt final : Stmt {
        ExprPtr fileNum;

        struct FieldItem {
            ExprPtr width;
            std::string varName;
        };

        std::vector<FieldItem> fields;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Field";
        }
    };

    struct OpenStmt final : Stmt {
        enum class AccessMode : int32_t { Default = 0, Read = 1, Write = 2, ReadWrite = 3 };
        enum class ShareMode : int32_t { Default = 0, Shared = 1, LockRead = 2, LockWrite = 3, LockReadWrite = 4 };

        ExprPtr fileName;
        ExprPtr legacyModeExpr;
        TokenKind mode = TokenKind::KwInput; // INPUT, OUTPUT, APPEND, RANDOM, BINARY
        AccessMode accessMode = AccessMode::Default;
        ShareMode shareMode = ShareMode::Default;
        std::optional<ExprPtr> fileNum;
        std::optional<ExprPtr> recLen;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Open";
        }
    };

    struct CloseStmt final : Stmt {
        std::vector<ExprPtr> fileNums; // empty = CLOSE ALL

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Close";
        }
    };

    // ── Graphics coordinate helper ───────────────────────────────────────────────

    struct Coordinate {
        ExprPtr x;
        ExprPtr y;
        bool step = false;
    };

    // ── GET / PUT (file I/O or graphics buffer) ──────────────────────────────────

    struct GetPutStmt final : Stmt {
        bool isGet = true;
        // File I/O fields
        ExprPtr fileNum;
        std::optional<ExprPtr> recNum;
        ExprPtr variable;
        // Graphics buffer fields
        bool isGraphics = false;
        Coordinate start;   // For PUT; also first corner for GET
        Coordinate end;     // Second corner for GET rectangle
        ExprPtr array;      // Target/source array expression
        std::string action; // PUT action: PSET, PRESET, XOR, OR, AND
        bool clip = false;  // _CLIP modifier (QB64)
        ExprPtr border;     // Optional border color expression for PUT

        [[nodiscard]] std::string_view NodeKind() const override {
            return "GetPut";
        }
    };

    // ── Graphics statements (LINE / CIRCLE / PAINT / PSET / PRESET) ───────────────

    struct LineStmt final : Stmt {
        Coordinate start;
        Coordinate end;
        bool startOmitted = false;
        ExprPtr color;
        enum class Style { None, Box, BoxFilled } style = Style::None;
        ExprPtr styleExpr; // Numeric line style pattern, used when style == None.

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Line";
        }
    };

    struct CircleStmt final : Stmt {
        Coordinate center;
        ExprPtr radius;
        ExprPtr color;
        ExprPtr startAngle;
        ExprPtr endAngle;
        ExprPtr aspect;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Circle";
        }
    };

    struct PaintStmt final : Stmt {
        Coordinate center;
        ExprPtr fill;
        ExprPtr border;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Paint";
        }
    };

    struct PsetStmt final : Stmt {
        Coordinate point;
        ExprPtr color;
        bool isPreset = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Pset";
        }
    };

    // ── WINDOW / VIEW coordinate transforms ──────────────────────────────────────────

    struct WindowStmt final : Stmt {
        Coordinate start;
        Coordinate end;
        bool screen = false; // WINDOW SCREEN
        bool reset = false;  // WINDOW with no arguments

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Window";
        }
    };

    struct ViewStmt final : Stmt {
        Coordinate start;
        Coordinate end;
        bool screen = false; // VIEW SCREEN
        bool reset = false;  // VIEW with no arguments
        ExprPtr fill;        // optional fill color
        ExprPtr border;      // optional border color

        [[nodiscard]] std::string_view NodeKind() const override {
            return "View";
        }
    };

    // ── VIEW PRINT (text viewport) ─────────────────────────────────────────────────

    struct ViewPrintStmt final : Stmt {
        std::optional<ExprPtr> topLine;
        std::optional<ExprPtr> bottomLine;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "ViewPrint";
        }
    };

    // ── PALETTE / PALETTE USING ────────────────────────────────────────────────────

    struct PaletteStmt final : Stmt {
        ExprPtr attribute; // PALETTE attribute, color
        ExprPtr color;
        bool isUsing = false;
        ExprPtr usingArray; // Array variable for PALETTE USING
        ExprPtr usingStart; // Optional array start index (default 0)
        ExprPtr usingCount; // Optional number of palette entries (default -1 = all)

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Palette";
        }
    };

    // ── _DEPTHBUFFER ──────────────────────────────────────────────────────────────

    struct DepthBufferStmt final : Stmt {
        enum class Mode { On, Off, Lock, Clear };

        Mode mode = Mode::On;
        ExprPtr handle; // nullptr means the primary surface (handle 0).

        [[nodiscard]] std::string_view NodeKind() const override {
            return "DepthBuffer";
        }
    };

    // ── _MAPTRIANGLE ───────────────────────────────────────────────────────────────

    struct MapPoint {
        ExprPtr x;
        ExprPtr y;
        ExprPtr z; // Only used for 3D destination coordinates.
        bool hasZ = false;
        bool step = false; // STEP makes (x,y) relative to the graphics cursor.
    };

    struct MapTriangleStmt final : Stmt {
        enum class Cull { None, Clockwise, Anticlockwise };
        enum class Smooth { None, Smooth, SmoothShrunk, SmoothStretched };

        bool seamless = false;
        Cull cull = Cull::None;
        std::array<MapPoint, 3> source;
        ExprPtr sourceImage;
        std::array<MapPoint, 3> dest;
        ExprPtr destImage; // nullptr means current _DEST / screen.
        Smooth smooth = Smooth::None;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "MapTriangle";
        }
    };

    // ── _PUTIMAGE ───────────────────────────────────────────────────────────────────

    struct PutImageStmt final : Stmt {
        Coordinate destStart; // (dx1, dy1) if destCoordGiven.
        Coordinate destEnd;   // (dx2, dy2) if destRectGiven.
        bool destCoordGiven = false;
        bool destRectGiven = false;

        ExprPtr sourceHandle; // nullptr means current _SOURCE.
        ExprPtr destHandle;   // nullptr means current _DEST.

        Coordinate sourceStart; // (sx1, sy1) if sourceCoordGiven.
        Coordinate sourceEnd;   // (sx2, sy2) if sourceRectGiven.
        bool sourceCoordGiven = false;
        bool sourceRectGiven = false;

        bool smooth = false; // _SMOOTH

        [[nodiscard]] std::string_view NodeKind() const override {
            return "PutImage";
        }
    };

    // ── TYPE ... END TYPE ─────────────────────────────────────────────────────────

    struct TypeField {
        std::string name;
        TypeRef type;
        SourceLocation location;

        struct DimensionSpec {
            int64_t lower = 0;
            int64_t upper = 0;
            bool lowerExplicit = false; // true when "lower TO upper" form was written
            bool unspecified = false;   // true for TYPE field declared as a() with empty parens
            ExprPtr lowerExpr;
            ExprPtr upperExpr;
        };

        std::vector<DimensionSpec> dimensions;
        bool isStatic = false;  // _STATIC array field (fixed-size)
        bool isDynamic = false; // _DYNAMIC array field (resizable at runtime)

        [[nodiscard]] bool IsArray() const {
            return !dimensions.empty();
        }
    };

    enum class TypePacking {
        Default, // Follows the compiler default (currently packed for QB64-PE compatibility)
        Packed,
        Aligned,
    };

    struct TypeDefStmt final : Stmt {
        std::string name;
        std::vector<TypeField> fields;
        TypePacking packing = TypePacking::Default;

        // Set by the hoisting pass: the canonical TypeSystem name. Empty means
        // the (uppercased) original `name` is used at module level; non-empty is
        // the mangled name for a routine-local TYPE.
        std::string resolvedTypeName;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "TypeDef";
        }
    };

    // ── _ENUM definitions ─────────────────────────────────────────────────────────

    struct EnumMember {
        std::string name;
        ExprPtr valueExpr;          // Optional explicit '= <expr>'
        int64_t evaluatedValue = 0; // Evaluated by semantic analyzer
        uint64_t evaluatedUint = 0;
        bool isUnsigned = false;
        SourceLocation location;
    };

    struct EnumDefStmt final : Stmt {
        std::string name;
        TypeRef underlyingType;
        std::vector<EnumMember> members;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "EnumDef";
        }
    };

    // ── SUB / FUNCTION definitions ────────────────────────────────────────────────

    struct ParamDecl {
        std::string name;
        TypeRef type;
        bool isArray = false;
        // Number of dimensions declared between the parentheses for an array parameter.
        // 0 means the dimension count is not explicitly specified (a() with no commas);
        // in that case it is inferred from actual arguments and body usage.
        // For non-array parameters this is also 0.
        int32_t arrayDimensions = 0;
        bool byRef = false;
        bool byVal = false;
        bool isConst = false;
        std::shared_ptr<Expr> defaultValue;
    };

    struct SubDefStmt final : Stmt {
        std::string name;
        std::vector<ParamDecl> params;
        StmtPtr body;
        Scope *scope = nullptr; // Owned by the symbol table
        bool isStatic = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "SubDef";
        }
    };

    struct FunctionDefStmt final : Stmt {
        std::string name;
        std::vector<ParamDecl> params;
        TypeRef returnType;
        StmtPtr body;
        Scope *scope = nullptr; // Owned by the symbol table
        bool returnByRef = false;
        bool isStatic = false;
        bool isDefFn = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "FunctionDef";
        }
    };

    struct ExitStmt final : Stmt {
        enum class Target { Sub, Function, DefFn, For, Do, While, Select, Case };
        Target target = Target::Sub;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Exit";
        }
    };

    struct ContinueStmt final : Stmt {
        [[nodiscard]] std::string_view NodeKind() const override {
            return "Continue";
        }
    };

    // ── DECLARE ───────────────────────────────────────────────────────────────────

    struct DeclareStmt final : Stmt {
        bool isSub = true;
        std::string name;
        std::string lib; // DECLARE LIBRARY "lib"
        std::string alias;
        bool isCdecl = false;
        bool isStaticLib = false;     // DECLARE STATIC LIBRARY
        bool isDynamicLib = false;    // DECLARE DYNAMIC LIBRARY
        bool isCustomTypeLib = false; // DECLARE CUSTOMTYPE LIBRARY
        bool isLibraryBlock = false;  // true for declarations inside a DECLARE LIBRARY block
        std::vector<ParamDecl> params;
        TypeRef returnType; // For FUNCTION declarations

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Declare";
        }
    };

    // ── COMMON / SHARED ───────────────────────────────────────────────────────────

    struct CommonStmt final : Stmt {
        std::string blockName; // Optional COMMON block name
        SourceLocation blockNameLocation;
        std::vector<DimDecl> vars;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Common";
        }
    };

    struct SharedStmt final : Stmt {
        std::vector<DimDecl> vars;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Shared";
        }
    };

    // ── DATA / READ / RESTORE ─────────────────────────────────────────────────────

    struct DataStmt final : Stmt {
        // Each DATA item as it appears in the source, including surrounding quotes
        // for string literals. This keeps spaces inside quoted strings and lets
        // unquoted strings contain spaces, exactly as QB64-PE's data buffer does.
        std::vector<std::string> items;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Data";
        }
    };

    struct ReadStmt final : Stmt {
        std::vector<ExprPtr> targets;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Read";
        }
    };

    struct RestoreStmt final : Stmt {
        std::optional<std::string> label;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Restore";
        }
    };

    // ── DEF type statement (DEFINT, DEFSNG, DEFDBL, DEFLNG, DEFSTR) ─────────────

    struct DefTypeStmt final : Stmt {
        TypeRef::Kind typeKind = TypeRef::Kind::Unknown;
        std::vector<std::pair<char, char>> ranges; // inclusive letter ranges, e.g. A-Z

        [[nodiscard]] std::string_view NodeKind() const override {
            return "DefType";
        }
    };

    // ── _DEFINE statement (general default-type statement) ───────────────────────

    struct DefineStmt final : Stmt {
        TypeRef type;
        std::vector<std::pair<char, char>> ranges; // inclusive letter ranges, e.g. A-Z

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Define";
        }
    };

    // ── DEF SEG statement ────────────────────────────────────────────────────────

    struct DefSegStmt final : Stmt {
        ExprPtr segment;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "DefSeg";
        }
    };

    // ── Miscellaneous single-statement nodes ─────────────────────────────────────

    struct EndStmt final : Stmt {
        std::optional<ExprPtr> exitCode;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "End";
        }
    };

    struct SystemStmt final : Stmt {
        std::optional<ExprPtr> exitCode;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "System";
        }
    };

    struct SwapStmt final : Stmt {
        ExprPtr a, b;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Swap";
        }
    };

    struct EraseStmt final : Stmt {
        struct Item {
            std::string name;   // base array name (or scalar variable)
            ExprPtr index;      // optional: subscript for obj(idx).member — null if absent
            std::string member; // optional: member field name (for obj.member or obj(idx).member)
            // For multi-level member chains (e.g. ERASE a(0).Boards(1).Grid):
            // memberObject holds the parent chain expression; member holds the leaf name.
            // When set, name/index are unused for code generation.
            ExprPtr memberObject;
        };

        std::vector<Item> arrays;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Erase";
        }
    };

    struct OnErrorStmt final : Stmt {
        enum class Mode { GotoLabel, ResumeNext, NewHandler, LastHandler, Disable };

        // ON ERROR GOTO label / ON ERROR RESUME NEXT / ON ERROR GOTO _NEWHANDLER label
        // / ON ERROR GOTO _LASTHANDLER / ON ERROR GOTO 0
        // ON _LOCAL ERROR ... variants set isLocal = true (QBX64 extension, PDS 7.1 compatibility):
        //   - handler label may be inside the same SUB/FUNCTION
        //   - handler is automatically restored when the procedure exits (RAII)
        Mode mode = Mode::GotoLabel;
        std::optional<std::string> label;
        bool isLocal = false;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "OnError";
        }
    };

    struct ResumeStmt final : Stmt {
        // RESUME  /  RESUME NEXT  /  RESUME label
        bool resumeNext = false;
        std::optional<std::string> label;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Resume";
        }
    };

    struct ErrorStmt final : Stmt {
        ExprPtr code;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "ErrorStmt";
        }
    };

    struct AssertStmt final : Stmt {
        ExprPtr condition;
        ExprPtr message;

        [[nodiscard]] std::string_view NodeKind() const override {
            return "Assert";
        }
    };

    // ── Top-level translation unit ────────────────────────────────────────────────

    // The root node produced by the parser for a single source file.
    struct TranslationUnit {
        std::string fileName;
        std::vector<StmtPtr> statements; // Top-level / module-level statements
    };

} // namespace QBC
