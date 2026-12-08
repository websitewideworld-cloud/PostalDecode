# Testing & Verification Guide

## 1. Required Build Configurations
- **Static & Shared Libraries**: `POSTALDECODE_BUILD_STATIC=ON`, `POSTALDECODE_BUILD_SHARED=ON`
- **Build Types**: `Release` and `Debug`
- **Platforms**: Windows (MSVC) and Ubuntu (GCC + ASan/UBSan via GitHub Actions)

## 2. Local Build & Test Commands (Windows / PowerShell)
```powershell
cmake -B build -DPOSTALDECODE_BUILD_SHARED=ON -DPOSTALDECODE_BUILD_STATIC=ON -DPOSTALDECODE_BUILD_TESTS=ON -DPOSTALDECODE_BUILD_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run C examples (static and shared):
```powershell
./build/Release/example_decode_gray_static.exe
./build/Release/example_decode_gray_shared.exe
./build/Release/example_decode_bars_static.exe
./build/Release/example_decode_bars_shared.exe
```

## 3. Sanitizers (Ubuntu / GCC)
Configured in `.github/workflows/ci.yml`:
```bash
cmake -B build-san -DCMAKE_BUILD_TYPE=Debug -DPOSTALDECODE_BUILD_SHARED=ON -DPOSTALDECODE_BUILD_STATIC=ON -DPOSTALDECODE_BUILD_TESTS=ON -DPOSTALDECODE_BUILD_EXAMPLES=OFF -DPOSTALDECODE_ENABLE_SANITIZERS=ON
cmake --build build-san
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1 ctest --test-dir build-san --output-on-failure
```

## 4. Test Coverage Areas
- **Unit Tests**: POSTNET, PLANET, four-state classification.
- **Integration Tests**: End-to-end `postal_decode_gray()` / `postal_decode_bars()` pipeline.
- **Regression / False-Positive Tests**: `tests/false_positives/test_false_positives.cpp`.
- **C API & Examples**: `examples/c/decode_gray.c` and `examples/c/decode_bars.c` (both static and shared).

## 5. GitHub Actions Inspection Commands
```powershell
gh run list --repo websitewideworld-cloud/PostalDecode --limit 15
gh run list --repo websitewideworld-cloud/PostalDecode --commit <COMMIT_SHA>
gh run watch <RUN_ID> --repo websitewideworld-cloud/PostalDecode --exit-status
gh run view <RUN_ID> --repo websitewideworld-cloud/PostalDecode
gh run view <RUN_ID> --repo websitewideworld-cloud/PostalDecode --log-failed
gh run view <RUN_ID> --repo websitewideworld-cloud/PostalDecode --json jobs
```

## 6. Verification Status Definitions
- `PASS`: Executed and succeeded.
- `FAIL`: Executed and failed.
- `NOT RUN`: Not executed.
- `BLOCKED`: Could not execute due to an identified blocker.
- `PENDING`: External workflow still running.
