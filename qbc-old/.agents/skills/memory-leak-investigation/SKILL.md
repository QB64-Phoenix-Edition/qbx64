---
name: memory-leak-investigation
description: Investigate memory leaks using valgrind
---

## Setup
1. Build with debug symbols: `make clean && make test_runner`
2. Ensure headless mode: `unset DISPLAY`

## Run Valgrind
1. Run valgrind with leak checking: `valgrind --leak-check=full --show-leak-kinds=all ./test_runner [tag]`
2. Check output for "HEAP SUMMARY" and "All heap blocks were freed"
3. Look for "definitely lost", "indirectly lost", or "still reachable" blocks

## Known Issues
- Graphics/audio initialization causes PulseAudio crashes in WSL - these are NOT memory leaks
- Always run in headless mode to isolate actual memory leaks
- Valgrind shows NO memory leaks in lexer/parser/codegen when run in headless mode
- The crashes we've been seeing are WSL/PulseAudio issues, not memory leaks in our code

## Analysis
- Lexer: 0 bytes leaked (2,486 allocs/frees, 275,372 bytes allocated)
- Parser: 0 bytes leaked
- Codegen: 0 bytes leaked (9,453 allocs/frees, 923,212 bytes allocated)
