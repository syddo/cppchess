# AGENTS.md: Chess game (C++ reference implementation)

## Project
Cross-platform chess game: human vs built-in AI engine. C++20, CMake, raylib (GUI), GoogleTest.
Targets: macOS, Windows, Linux. Spec: docs/SPEC.md (follow its milestones in order).

## Layers (one-way dependencies)
- src/core   : board, movegen, rules, FEN/PGN. No I/O, no threads, no GUI.
- src/engine : eval + search, depends on core only.
- src/app    : raylib GUI, depends on core + engine. Only layer that knows about windows/files.

## Commands
- Configure: cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
- Build:     cmake --build build
- Test:      ctest --test-dir build --output-on-failure
- Sanitizers: add -DCHESS_SANITIZE=ON

## Rules
1. Write or update the test first, then the code. Never edit a test just to make it pass.
2. Work in small steps (one file or function group), build and run tests after each step.
3. Pin dependency versions exactly: raylib 5.5, GoogleTest v1.15.2. Do not guess newer APIs.
4. Warnings are on (-Wall -Wextra -Wpedantic -Wshadow -Wconversion); fix them, do not silence them.
5. No raw owning pointers, no global mutable state, no undefined behavior.
6. Do not add features outside the current milestone.
7. When a command fails, show the exact error and fix the root cause.