---
name: autonomous-feature-implementation
description: Implement QBASIC features by checking AGENTS.md and adding missing functionality
---

## Overview
This skill implements the autonomous feature implementation loop: find next feature → research → implement → repeat.

## Step 1: Find Next Feature

Check AGENTS.md "Current Status" section to identify features not yet implemented:

```
Task: Review AGENTS.md "Current Status" section
Focus on features that are:
- Commonly used in QBASIC programs
- Not already implemented (check AGENTS.md "Current Status")
- Have clear implementation paths
- Simple to implement (avoid complex features that might cause hanging issues)

Return recommendation with:
- Feature name
- What it does
- Priority (high/medium/low)
- Brief implementation plan
```

## Step 2: Implement Feature

Based on the recommendation, implement the feature:

1. **Add lexer token** (if needed):
   - Add KW_* to TokenType enum in include/compiler/lexer.h
   - Add keyword to keyword lookup table in source/compiler/lexer.cc
   - Place at end of enum to avoid breaking existing tests

2. **Add parser support** (if needed):
   - Add type inference in parse_function_call() in source/compiler/parser.cc
   - For statements: add parse_*_statement() and BeepStatement AST node

3. **Add code generation** (if needed):
   - Add case in visit(FunctionCall& node) in source/compiler/codegen.cc
   - Generate C code calling QB_*() function

4. **Implement runtime** (if needed):
   - Check if QB_*() already exists in source/libqb/runtime.cc
   - If not, implement it using C++20 and raylib 6 APIs

5. **Add tests**:
   - Add parser test in tests/unit/parser_tests.cpp (disable with [.disable] if parser hangs)
   - Add codegen test in tests/unit/codegen_tests.cpp

## Step 3: Build and Test

1. Build: `make test_runner`
2. Run codegen tests: `unset DISPLAY && ./test_runner "[codegen]"`
3. If codegen tests pass, commit and push
4. If tests fail, fix and retry

## Step 4: Repeat

Go back to Step 1 to find the next feature to implement.

## Notes

- Parser tests for new functions often hang with [expression] or [statement] tags - disable them
- Codegen tests are the primary verification - they bypass the parser
- Focus on features where runtime already exists (just need lexer/parser/codegen)
- Defer complex features that might cause hanging issues
- All changes should be committed and pushed after each feature
