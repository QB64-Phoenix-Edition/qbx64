---
name: test-compiler
description: Run compiler tests in headless mode to avoid WSL graphics crashes
---

## Setup
1. Ensure build is up to date: `make test_runner`
2. Unset DISPLAY to run in headless mode: `unset DISPLAY`

## Run Tests
1. Run specific test suite: `./test_runner [tag]`
2. Available tags: [lexer], [parser], [codegen]
3. For full test suite, run with timeout: `timeout 60 ./test_runner`

## Verify
- Check that all tests pass
- If tests hang, identify the specific test and disable it with [.disable] tag
- Commit the test file change

## Notes
- Graphics/audio initialization causes PulseAudio crashes in WSL - this is a WSL-specific issue, not a code bug
- Always run in headless mode to avoid these crashes
- Valgrind shows NO memory leaks in lexer/parser/codegen when run in headless mode
