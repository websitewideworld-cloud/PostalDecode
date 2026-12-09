# PostalDecode

**PostalDecode** (`1.0.0`) is an independent, standalone, open-source C/C++ postal barcode decoding library with a stable C99-compatible public API/ABI, a C++17 internal implementation, and **zero third-party runtime dependencies**, licensed under the **Apache License 2.0**.

It performs 100% local, offline decoding and is designed for integration into C, C++, Dart/Flutter FFI, Android NDK, and other native or FFI-capable applications.

## Supported Formats (9 Symbologies)

1. **USPS POSTNET** (`POSTAL_FORMAT_POSTNET`) — 5-digit, 9-digit (ZIP+4), and 11-digit (DPBC) variants; Mod-10 check
2. **USPS PLANET** (`POSTAL_FORMAT_PLANET`) — 12-digit and 14-digit variants; Mod-10 check
3. **Royal Mail RM4SCC** (`POSTAL_FORMAT_RM4SCC`) — 4-state; start/stop framing; row/column Mod-6 checksums
4. **PostNL KIX** (`POSTAL_FORMAT_KIX`) — 4-state; no start/stop framing; no checksum
5. **Japan Post Customer Barcode** (`POSTAL_FORMAT_JAPAN_POST`) — 67 bars; Mod-19 check character (`CC8`), strict `CC4` filler
6. **USPS Intelligent Mail Barcode (IMb)** (`POSTAL_FORMAT_IMB`) — 65 bars; 20/25/29/31-digit payloads; CRC-11 (`0xF35`)
7. **Australia Post 4-State** (`POSTAL_FORMAT_AUSPOST`) — 37/52/67 bars; N-table + C-table; GF(64) Reed-Solomon
8. **Royal Mail Mailmark 4-State** (`POSTAL_FORMAT_MAILMARK`) — Barcode C (66 bars, 22 chars) and Barcode L (78 bars, 26 chars); GF(32) Reed-Solomon
9. **Korean Postal Authority Code** (`POSTAL_FORMAT_KOREA_POST`) — Legacy 6-digit + Mod-10 check (7-digit output); 3-of-5 positional encoding

See [docs/SUPPORTED_FORMATS.md](docs/SUPPORTED_FORMATS.md) for full format details and limitations.

## Public C API Overview

Defined in [include/postaldecode/postaldecode.h](include/postaldecode/postaldecode.h):
- `postal_version()`
- `postal_create()`
- `postal_destroy()`
- `postal_decode_gray()`
- `postal_decode_bars()`
- `postal_free_results()`

See [docs/INTEGRATION_GUIDE.md](docs/INTEGRATION_GUIDE.md) for C/C++ and Flutter/Dart FFI integration examples, grayscale input requirements, and troubleshooting.

## Build and Test

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DPOSTALDECODE_BUILD_SHARED=ON -DPOSTALDECODE_BUILD_STATIC=ON -DPOSTALDECODE_BUILD_TESTS=ON -DPOSTALDECODE_BUILD_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Documentation & Policies
- [Integration Guide](docs/INTEGRATION_GUIDE.md)
- [Supported Formats](docs/SUPPORTED_FORMATS.md)
- [Changelog](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)
- [Security Policy](SECURITY.md)
- [License (Apache-2.0)](LICENSE)
