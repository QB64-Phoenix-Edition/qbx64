---
name: memory-leak-investigation
description: Investigate memory leaks in QBX64 compiler and runtime binaries using Valgrind and sanitizers
---

# QBX64 Memory Leak & Sanitizer Investigation

Use this skill when investigating memory leaks, invalid memory accesses, or address-sanitizer issues in the compiler or runtime.

## 1. Compiler Leak Checking with Valgrind (Linux / WSL)

1. **Build with debug info**:
   ```bash
   make clean && make DEBUG=1 compiler
   ```

2. **Run Valgrind on `qbc`**:
   ```bash
   valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./qbc path/to/program.bas -o program
   ```

3. **Check HEAP SUMMARY**:
   - Verify `definitely lost: 0 bytes in 0 blocks`.
   - Inspect any unfreed allocations.

## 2. Test Runner Memory Investigation

1. **Build test runner with debug symbols**:
   ```bash
   make clean && make DEBUG=1 test_runner
   ```

2. **Run test runner under Valgrind** (isolate to a specific category):
   ```bash
   valgrind --leak-check=full --show-leak-kinds=all ./test_runner [arrays]
   ```

## 3. Clang Address Sanitizer (ASan) & UB Sanitizer (UBSan)

To compile with Clang's Address & Undefined Behavior Sanitizers:

```bash
make clean
make CXXFLAGS="-Wall -Wextra -std=gnu++20 -fsanitize=address,undefined -g" compiler
```

Run the resulting binary; ASan will print detailed stack traces on heap/stack buffer overflows, use-after-free, or memory leaks on exit.
