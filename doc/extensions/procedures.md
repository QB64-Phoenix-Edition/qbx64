# Procedure Extensions and Modifiers

QBX64 extends standard QuickBASIC and QB64-PE procedure handling with explicit parameter passing modes (`BYVAL` and `BYREF`), default argument values, `CONST` parameter protection, explicit function return type clauses (`FUNCTION ... AS <type>`), prefix `STATIC` syntax, return-value discarding via `CALL`, and extended procedural `DECLARE` capabilities (`ALIAS`, `LIBRARY`, `CDECL`).

---

## 1. Parameter Modifiers, Defaults, and `CONST` Parameters

### QB64-PE Baseline

QB64-PE accepts parameter declarations of the form `SUB PrintSum (n AS INTEGER, m AS INTEGER)`. It rejects `BYVAL` or `BYREF` keywords inside user-defined `SUB`/`FUNCTION` bodies (restricting them to `DECLARE LIBRARY`), does not support `DEF FN`, does not permit default parameter values, and does not support `CONST` parameter modifiers.

### Extended Syntax

```basic
SUB | FUNCTION | DEF FN name ([CONST] [BYVAL | BYREF] param [AS type] [= defaultExpr], ...)
```

- **Default Mode (`BYREF`)**: Parameters are passed by reference by default (the caller's variable can be modified by the procedure).
- **`BYVAL`**: Passes a local copy; mutations inside the procedure do not affect the caller's variable.
- **Default Parameter Values**: Parameters may specify default expressions (`= defaultExpr`). Missing arguments at call sites are filled in automatically. If a default value is supplied for a `BYREF` parameter, omitted arguments pass a temporary copy initialized to that default value.
- **`CONST` Parameters**: Marks a parameter as read-only inside the procedure body.
  - In `SUB`/`FUNCTION`, `CONST` defaults to `CONST BYREF` (preventing mutation without making an unnecessary copy).
  - In `DEF FN`, `CONST` defaults to `CONST BYVAL` (matching `DEF FN`'s default `BYVAL` scalar semantics).
  - Explicit combinations like `CONST BYVAL n AS INTEGER` and `CONST BYREF arr() AS INTEGER` are supported.
- A literal, arithmetic result, conditional expression, value-returning function call, or parenthesized argument can initialize a `BYREF` temporary. For example, `Bump _IIF(flag, a, b)` gives `Bump` a reference to a copy of the selected value. A typed scalar temporary follows the parameter type's assignment conversion rules for call results. With `-w`, the compiler warns about implicit copies for mutable parameters. Parenthesizing an argument requests a copy explicitly and suppresses the warning.

`_IIF(condition, first, second)` evaluates the condition once and converts only
the selected branch to the common result type. Matching branch types retain
their type. Mixed numeric branches use arithmetic promotion, and different
string types yield a variable-length `STRING`. For example,
`_IIF(flag, 1.5#, 2)` produces a `DOUBLE` value.

### Restrictions

- `CONST` parameters cannot appear on the LHS of assignments, in `INPUT`/`READ`, in `SWAP`, or as `FOR` loop counters.
- A `CONST` array parameter cannot be `REDIM`ed, `ERASE`d, or passed to a non-`CONST` `BYREF` array parameter.
- A `CONST` scalar (parameter, variable, or literal) passed to a non-`CONST` `BYREF` parameter automatically creates a temporary copy to protect the caller's value.

---

## 2. Explicit Function Return Types (`FUNCTION ... AS <type>`)

### QB64-PE Baseline

In QB64-PE, a function's return type is determined solely by a type suffix (`%`, `&`, `!`, `#`, `$`, `%%`, etc.) attached to the function name (e.g. `FUNCTION AddNumbers& (a, b)`). QB64-PE rejects explicit `AS <type>` clauses on function headers.

### Extended Syntax

```basic
FUNCTION name [([parameters])] [BYREF | BYVAL] [AS <type>] [STATIC]
    name = returnValue
END FUNCTION
```

- **`AS <type>` Clause**: Specifies the return type explicitly, supporting any primitive numeric type, string, or User Defined Type (`TYPE`).
- **`BYREF` Return Mode**: When declared as `FUNCTION Foo BYREF AS <type>`, the function returns a reference to its own static internal result slot rather than returning a value copy.
- Can be combined with parameters and trailing `STATIC`.

---

## 3. `STATIC` Procedure Syntax (Prefix and Postfix)

### Extended Syntax

In QuickBASIC 4.5, `STATIC` is placed at the end of the procedure definition line:

```basic
SUB BoxInit () STATIC
```

To maintain compatibility with Microsoft PDS 7.1 / VBDOS 1.0 code and provide clean procedure definitions, QBX64 also allows the `STATIC` keyword to be placed **before** the `SUB`, `FUNCTION`, or `DEF FN` keywords:

```basic
STATIC SUB BoxInit ()
    DIM c AS INTEGER   ' Preserves value across invocations
    c = c + 1
END SUB

STATIC FUNCTION RandInt% (lower, upper)
    DIM counter AS LONG
    counter = counter + 1
END FUNCTION

STATIC DEF FNMyFunc (x) = x * 2
```

Both prefix and postfix forms are semantically identical. In a `STATIC` procedure, local variables retain their values across invocations (emitted as `static` storage in C++) instead of being reinitialized on each call.

---

## 4. `CALL` and `CALLS` Procedure Invocation & Return Discarding

### Extended Syntax

In QuickBASIC 4.5, BASIC 7.1 PDS, and VBDOS, `CALLS` was a companion statement to `CALL`. Originally used in 16-bit real mode to invoke far/non-BASIC routines with segmented (`SEG`) addresses, in modern 64-bit flat memory architectures all addresses and references are flat 64-bit pointers. In QBX64, `CALLS` and `CALL` are interchangeable statements for procedure dispatch:

```basic
CALL name[(argumentlist)]
CALLS name[(argumentlist)]
```

A user procedure can be called before its definition in the same module. To call a procedure defined in another module or library, provide a matching `DECLARE` in the calling module. This applies to bare calls, `CALL`, and `CALLS`.

A bare `Name:` at the start of a line defines a label. Use `CALL Name: ...` to invoke a SUB without arguments before another statement on the same line. With `-w`, QBX64 warns when the label matches a SUB callable without arguments.

- **Parentheses Requirement**: Both `CALL` and `CALLS` strictly require parentheses when arguments are passed (`CALL MySub(a, b)` and `CALLS MySub(a, b)`). Calling with arguments without parentheses (e.g. `CALLS MySub 5`) emits a compile-time error.
- **No-Argument Invocation**: When no arguments are passed, both forms omit parentheses (`CALL MySub` and `CALLS MySub`). Empty parentheses (`CALLS MySub()`) are rejected at compile time.
- **`FUNCTION` / `DEF FN` Return Discarding**: QB64-PE requires `CALL` to target `SUB`s only. In QBX64, both `CALL` and `CALLS` may be used with user-defined `FUNCTION` and `DEF FN` procedures when the procedure is executed solely for its side effects and the return value is intentionally discarded:

```basic
FUNCTION Tick (BYVAL n AS INTEGER) AS INTEGER
    SHARED counter
    counter = counter + 1
    Tick = n + 1
END FUNCTION

DIM counter AS INTEGER
CALL Tick(5)       ' Executes Tick; return value discarded
CALLS Tick(5)      ' Executes Tick; return value discarded
PRINT counter      ' 2
```

> **Note**: A bare function call at the statement level without `CALL` or `CALLS` (e.g., `Tick(5)`) is rejected with a compiler error, preventing accidental loss of return values.

---

## 5. Procedural `DECLARE` Extensions

### Extended Syntax

```basic
DECLARE SUB Foo
DECLARE FUNCTION Bar% ()
DECLARE FUNCTION Baz ALIAS "baz_impl" (BYVAL x AS LONG) AS LONG
DECLARE FUNCTION LibCall LIBRARY "mylib" (BYVAL n AS INTEGER = 7) AS LONG
DECLARE SUB CCall CDECL ALIAS "c_func" (BYVAL x AS LONG)
```

- Procedural `DECLARE` statements accept `AS <type>` explicit return types.
- Parameters may specify `BYVAL`/`BYREF` and default argument values matching the implementation.
- `ALIAS "external_symbol"` specifies the external symbol name in the generated code.
- `LIBRARY "libname"` attaches the declaration to an external library.
- `CDECL` specifies C language linkage (`extern "C"`), while omitting `CDECL` on external declarations produces C++ linkage (see [cdecl.md](cdecl.md) for details).
- Declarations may appear anywhere (including inside routines or control blocks) and are collected at module scope.

---

## Related Tests

- `tests/compile_tests/procedures/cdecl_c_linkage.bas`
- `tests/compile_tests/procedures/cdecl_mixed.bas`
- `tests/compile_tests/procedures/cdecl_standalone_cpp.bas`
- `tests/compile_tests/procedures/cdecl_attr_order.bas`

- `tests/compile_tests/procedures/function_sub_extensions.bas`
- `tests/compile_tests/procedures/static_procedures_prefix.bas`
- `tests/compile_tests/procedures/call_function_discard_return.bas`
- `tests/compile_tests/procedures/calls_sub_basic.bas`
- `tests/compile_tests/procedures/calls_sub_no_args.bas`
- `tests/compile_tests/procedures/calls_function_discard.bas`
- `tests/compile_tests/procedures/calls_array_arg.bas`
- `tests/compile_tests/procedures/calls_arguments_require_parens.bas`
- `tests/compile_tests/procedures/calls_arguments_empty_parens.bas`
- `tests/compile_tests/procedures/calls_target_required.bas`
- `tests/compile_tests/procedures/byref_default_allowed.bas`
- `tests/compile_tests/procedures/byref_literal_argument.bas`
- `tests/compile_tests/procedures/byref_implicit_literal_argument.bas`
- `tests/compile_tests/procedures/byref_implicit_variable_mutation.bas`
- `tests/compile_tests/procedures/byref_return_as_lvalue.bas`
- `tests/compile_tests/def_fn/def_fn_byref_param.bas`
- `tests/compile_tests/def_fn/def_fn_default_param.bas`
- `tests/compile_tests/def_fn/def_fn_array_param.bas`
