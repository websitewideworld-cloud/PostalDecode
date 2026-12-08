# PostalDecode

**PostalDecode** is an independent, standalone, open-source C/C++ postal barcode decoding library with a stable C99-compatible public API/ABI.

It performs 100% local, offline decoding with **zero third-party runtime dependencies** and is designed for integration into any application or language (C, C++, Dart/Flutter FFI, Android JNI, Python ctypes/CFFI, Swift, C# P/Invoke, Rust, WebAssembly).

## Supported Formats

### Phase 1 (Implemented)
- **US POSTNET** (5-digit ZIP, 9-digit ZIP+4, 11-digit DPBC; 32/52/62 bars; Mod-10 check)
- **US PLANET** (12-digit and 14-digit; 62/72 bars; Mod-10 check)

### Planned (Future Phases)
- **Phase 2:** Royal Mail RM4SCC, PostNL KIX
- **Phase 3:** Japan Post Customer Barcode, USPS Intelligent Mail Barcode (IMb)
- **Phase 4:** Australia Post 4-State Barcode

## Build Requirements

- CMake 3.16+
- C++17 compiler (MSVC, GCC, or Clang) and C99 compiler (for C examples)

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## Public API Overview

- `postal_version()` — Returns library version string.
- `postal_create()` / `postal_destroy()` — Manages opaque `PostalContext*` handles (independent contexts are thread-safe).
- `postal_decode_gray()` — Decodes 8-bit grayscale image buffers (`pixels`, `width`, `height`, `stride`, `opts`, `out_results`).
- `postal_decode_bars()` — Decodes pre-extracted `PostalBarState` sequences directly.
- `postal_free_results()` — Frees result arrays allocated by `postal_decode_gray()`.

## License

Original PostalDecode code is licensed under the **Apache License, Version 2.0** (see [LICENSE](LICENSE) and [NOTICE](NOTICE)).
