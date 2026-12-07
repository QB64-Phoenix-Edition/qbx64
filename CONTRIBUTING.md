# Contributing to QBX64

Thank you for your interest in contributing to QBX64!

## Getting Started

For build instructions and prerequisites, see the [Quick start](README.md#quick-start) section in the main README.

For detailed architecture, coding conventions, and project-specific guidelines, see [AGENTS.md](AGENTS.md). This document is essential reading for anyone working on the compiler or runtime.

## Development Workflow

### Branching

- Create feature branches from `main`
- Use descriptive branch names (e.g., `feature/add-gl-builtins`, `fix/memory-leak`, `docs/update-readme`)
- Keep branches focused on a single feature or fix

### Commit Messages

- Follow conventional commit format where possible (e.g., `feat: add support for _BIT type`, `fix: correct array bounds checking`)
- Reference issue numbers where applicable (e.g., `Closes #123`)
- Keep commit messages concise but descriptive

### Pull Requests

- PRs must pass CI across all 6 platforms (linux-x64, windows-x64, macos-x64, linux-arm64, windows-arm64, macos-arm64)
- Include tests for new features and bug fixes
- Update documentation (AGENTS.md, doc/extensions/, etc.) as needed
- Reference [AGENTS.md](AGENTS.md) for coding conventions and architectural guidelines
- PRs should be small and focused for easier review

## Testing

### Running Tests

```bash
make test              # Run full test suite
./test_runner [arrays]  # Run specific test category
./test_runner "compile/cat" -c "<case>"  # Run specific test case
```

- Use targeted test runs (e.g., `./test_runner "[arrays]"`) for localized changes
- Run the full test suite only for large, cross-cutting, or sweeping changes (takes ~20+ minutes)
- Test cases must use `_ECHO` (not `PRINT`) and exit with `SYSTEM` (not `END`)

### CI Requirements

- CI tests on all 6 platforms: linux-x64, windows-x64, macos-x64, linux-arm64, windows-arm64, macos-arm64
- All platforms must pass before merge
- Full test suite runs on release builds
- CI automatically cancels in-progress runs on new branch pushes (except for `main`)

### Test Coverage

- Add compile tests in `tests/compile_tests/<category>/` for new language features
- Use `.err` files for expected error diagnostics
- Use `.output` files for expected stdout
- Use `.flags` files for compiler flag overrides
- Mark tests that should not be executed with `.compile-only`

## Issue Reporting

### Bug Reports

When reporting bugs, please include:

- **Title**: Concise description of the issue
- **Steps to reproduce**: Minimal code example that demonstrates the problem
- **Expected behavior**: What you expected to happen
- **Actual behavior**: What actually happened (include error messages if applicable)
- **Environment**: OS, architecture (x64/ARM64), Clang version
- **Additional context**: Reference to QB64-PE or MS-BASIC behavior if applicable

### Feature Requests

When proposing new features, please include:

- **Use case description**: What problem does this feature solve?
- **Proposed implementation**: How do you envision this working?
- **Reference behavior**: Reference to QB64-PE, MS-BASIC, PDS 7.1, or VBDOS 1.0 behavior if applicable
- **Alternatives considered**: Other approaches you've considered

### Questions and Discussions

For questions about usage, implementation details, or design decisions, please:

- Check [AGENTS.md](AGENTS.md) and [doc/](doc/) first
- Search existing issues and discussions
- Open a discussion or issue with the "question" label

## Coding Standards

See [AGENTS.md](AGENTS.md) for detailed guidelines on:

- **C++ Standards**: `gnu++20` minimum, no `using namespace std;`, use fixed-width types
- **Type Mapping**: BASIC to C++ type mappings (INTEGER → int16_t, etc.)
- **Emitted Identifiers**: Naming conventions for functions, subroutines, types, variables
- **Compiler Rules**: Strict procedure dichotomy, reserved keywords, AST cloning
- **Runtime Principles**: Self-contained, dependency hierarchy, threading model
- **Diagnostic Style**: Error message formatting and capitalization
- **Platform Portability**: Windows, macOS, and Linux-specific guidelines

### Formatting

Run `make format` before committing to ensure code style consistency:

```bash
make format    # Format both C++ and BASIC files
```

- **C++**: Formatted with clang-format using `.clang-format` config
- **BASIC**: Formatted with `qbc -y` pretty-printer

### Subprocess Spawning

- Restricted exclusively to `QBX::Process` (runtime) and `QBC::Process` (compiler)
- Never call `system()`, `popen()`, `fork()`, `exec*()`, or `CreateProcess` directly

## Documentation

- Update [AGENTS.md](AGENTS.md) when adding new architectural rules or conventions
- Document QBX64-specific extensions in [doc/extensions/](doc/extensions/)
- Add learnings and architectural decisions to [doc/LEARNINGS.md](doc/LEARNINGS.md)
- Keep root `AGENTS.md` concise (under 16 KiB) to avoid instruction truncation

## License

Contributions are licensed under the same terms as the project. See [LICENSE.txt](LICENSE.txt) for details.

By contributing, you agree that your contributions will be licensed under the project's license.
