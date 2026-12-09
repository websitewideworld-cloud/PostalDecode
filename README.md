# PostalDecode

**PostalDecode** is an independent, standalone, open-source C/C++ postal barcode decoding library with a stable C99-compatible public API/ABI.

It performs 100% local, offline decoding with **zero third-party runtime dependencies** and is designed for integration into any application or language (C, C++, Dart/Flutter FFI, Android JNI, Python ctypes/CFFI, Swift, C# P/Invoke, Rust, WebAssembly).

See [docs/INTEGRATION_GUIDE.md](docs/INTEGRATION_GUIDE.md) for full integration instructions, C/Flutter FFI examples, and troubleshooting.

## Supported Formats

### Supported Formats
- **US POSTNET** (Legacy: 5-digit ZIP, 9-digit ZIP+4, 11-digit DPBC; 32/52/62 bars; Mod-10 check)
- **US PLANET** (Legacy: 12-digit and 14-digit; 62/72 bars; Mod-10 check)
- **USPS Intelligent Mail Barcode (IMb)** (65 bars; 20/25/29/31-digit payloads; CRC-11 `0xF35`)
- **Australia Post 4-State** (37/52/67 bars; FCC + DPID via N-table; Customer Info via 64-entry C-table; GF(64) Reed-Solomon 2-symbol error correction; proprietary customer-info encodings unsupported)
- **Royal Mail RM4SCC** (4-state; start/stop framing; row/col Mod-6 checksums)
- **PostNL KIX** (4-state; no start/stop framing; no checksum)
- **Japan Post Customer Barcode** (67 bars; Mod-19 checksum)

### Image Input Capabilities
- 8-bit grayscale buffer input (`postal_decode_gray()`), Otsu thresholding, non-contiguous row stride, and 0/90/180/270° rotation.
- Arbitrary-angle deskewing and perspective correction are **not** implemented.

## Build Requirements

- CMake 3.16+
- C++17 compiler (MSVC, GCC, or Clang) and C99 compiler (for C examples)

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
cmake --install build --prefix /path/to/stage
```

Downstream CMake consumer usage:
```cmake
find_package(PostalDecode CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE PostalDecode::postaldecode) # or PostalDecode::postaldecode_static
```

## Public API Overview

- `postal_version()` — Returns library version string.
- `postal_create()` / `postal_destroy()` — Manages opaque `PostalContext*` handles (independent contexts are thread-safe).
- `postal_decode_gray()` — Decodes 8-bit grayscale image buffers (`pixels`, `width`, `height`, `stride`, `opts`, `out_results`).
- `postal_decode_bars()` — Decodes pre-extracted `PostalBarState` sequences directly.
- `postal_free_results()` — Frees result arrays allocated by `postal_decode_gray()`.

## License

Original PostalDecode code is licensed under the **Apache License, Version 2.0** (see [LICENSE](LICENSE) and [NOTICE](NOTICE)).
