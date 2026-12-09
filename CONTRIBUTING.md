# Contributing to PostalDecode

Thank you for your interest in contributing to PostalDecode.

## Prerequisites
- CMake 3.16+
- C++17 compiler (MSVC, GCC, or Clang) and C99 compiler (for C examples)

## Building and Testing
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DPOSTALDECODE_BUILD_SHARED=ON -DPOSTALDECODE_BUILD_STATIC=ON -DPOSTALDECODE_BUILD_TESTS=ON -DPOSTALDECODE_BUILD_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Guidelines
- Preserve the C99-compatible public API/ABI (`include/postaldecode/`).
- Keep zero third-party runtime dependencies.
- Add unit and regression tests for any bug fix or new format behavior.
- Ensure `git diff --check` passes and all CTest targets pass before opening a pull request.
