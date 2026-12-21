# PostalDecode

[![PostalDecode CI](https://github.com/websitewideworld-cloud/PostalDecode/actions/workflows/ci.yml/badge.svg)](https://github.com/websitewideworld-cloud/PostalDecode/actions/workflows/ci.yml)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache--2.0-blue.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.0.0-brightgreen.svg)](CHANGELOG.md)
[![C99 API](https://img.shields.io/badge/API-C99-lightgrey.svg)](include/postaldecode/postaldecode.h)
[![C++17](https://img.shields.io/badge/core-C%2B%2B17-00599C.svg)](CMakeLists.txt)

**PostalDecode** is a standalone, 100% offline C/C++ postal barcode decoding library with a stable C99-compatible public API/ABI, a C++17 internal implementation, and **zero third-party runtime dependencies**.

It decodes **9 international postal barcode symbologies** from caller-provided 8-bit grayscale image buffers or pre-extracted bar-state sequences, making it straightforward to embed in C, C++, Android NDK, Dart/Flutter FFI, Python, Rust, Swift, C#, or WebAssembly applications.

---

## Table of Contents

- [Features](#features)
- [Supported Postal Formats](#supported-postal-formats)
- [Architecture](#architecture)
- [Requirements](#requirements)
- [Quick Start](#quick-start)
- [Usage Example (C99)](#usage-example-c99)
- [CMake Options & Integration](#cmake-options--integration)
- [Public C API Reference](#public-c-api-reference)
- [Project Structure](#project-structure)
- [Documentation](#documentation)
- [Known Limitations](#known-limitations)
- [Contributing](#contributing)
- [License](#license)

---

## Features

- **Offline & Self-Contained** — Runs locally with zero network calls and zero third-party runtime dependencies.
- **Stable C99 Public API / ABI** — Clean C header interface (`include/postaldecode/`) with explicit memory ownership and C++ exception containment at the ABI boundary.
- **Thread-Safe Contexts** — Each `PostalContext` is independent; concurrent decoding across separate contexts is thread-safe.
- **Dual Input Modes** — Decode directly from 8-bit grayscale image buffers (`postal_decode_gray()`) or pre-extracted bar-state arrays (`postal_decode_bars()`).
- **Built-In Image Pipeline** — Handles arbitrary row stride (`stride >= width`), Otsu binarization, and `0°` / `90°` / `180°` / `270°` rotations.
- **Automatic Format Detection** — Pass `POSTAL_FORMAT_AUTO` to identify supported symbologies automatically.
- **Static & Shared Builds** — CMake exports both static and shared library targets for downstream consumers.

---

## Supported Postal Formats

PostalDecode supports **9** postal barcode symbologies. Payload-length variants (such as POSTNET 5/9/11, PLANET 12/14, and Mailmark Barcode C/L) belong to their respective symbologies.

| # | Format | Postal Authority | Type | Variants / Bar Counts | Validation / Checksum | Enum (`PostalFormat`) |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | **USPS POSTNET** | USPS (United States) | 2-state | 5-digit (32 bars), 9-digit (52 bars), 11-digit (62 bars) | Mod-10 check digit | `POSTAL_FORMAT_POSTNET` (`2`) |
| 2 | **USPS PLANET** | USPS (United States) | 2-state | 12-digit (62 bars), 14-digit (72 bars) | Mod-10 check digit | `POSTAL_FORMAT_PLANET` (`3`) |
| 3 | **Royal Mail RM4SCC** | Royal Mail (UK) | 4-state | Variable length alphanumeric | Row/Column Mod-6 checksums | `POSTAL_FORMAT_RM4SCC` (`4`) |
| 4 | **PostNL KIX** | PostNL (Netherlands) | 4-state | Variable length (4 bars/char; locator >= 20 bars) | None (`check_digit_valid = 0`) | `POSTAL_FORMAT_KIX` (`5`) |
| 5 | **Japan Post Customer Barcode** | Japan Post (Japan) | 4-state | 67 bars (20 chars + check) | Mod-19 (`CC8` = `FDT`), strict `CC4` filler | `POSTAL_FORMAT_JAPAN_POST` (`6`) |
| 6 | **USPS Intelligent Mail (IMb)** | USPS (United States) | 4-state | 65 bars (20/25/29/31-digit payloads) | 11-bit CRC-11 (`0xF35`) | `POSTAL_FORMAT_IMB` (`7`) |
| 7 | **Australia Post 4-State** | Australia Post (Australia) | 4-state | 37, 52, or 67 bars (`AT` start/stop) | GF(64) Reed-Solomon (up to 2 symbols) | `POSTAL_FORMAT_AUSPOST` (`8`) |
| 8 | **Royal Mail Mailmark 4-State** | Royal Mail (UK) | 4-state | Barcode C (66 bars, 22 chars), Barcode L (78 bars, 26 chars) | GF(32) Reed-Solomon (`0x25`) + postcode offset | `POSTAL_FORMAT_MAILMARK` (`9`) |
| 9 | **Korean Postal Authority Code** | Korea Post (South Korea) | Positional 3-of-5 | Legacy 6-digit + Mod-10 check (7 digits, 42 slots) | Mod-10 check digit | `POSTAL_FORMAT_KOREA_POST` (`10`) |

See [docs/SUPPORTED_FORMATS.md](docs/SUPPORTED_FORMATS.md) for detailed encoding rules and limitations.

---

## Architecture

```mermaid
flowchart LR
    A["Caller Image Buffer<br/>(8-bit Grayscale)"] --> B["Otsu Binarization<br/>& 0/90/180/270° Rotation"]
    B --> C["Band Localization<br/>& Positional Extraction"]
    C --> D["2-State / 4-State<br/>Bar Classification"]
    D --> E["Format Decoders<br/>(9 Symbologies)"]
    E --> F["Checksum / RS / CRC<br/>Validation"]
    F --> G["PostalResultList<br/>(Caller Frees)"]
```

Encoded image files (PNG, JPEG, GIF, WebP, BMP) are decoded by the host application before calling `postal_decode_gray()`. Transparent images must be composited onto a white background before grayscale conversion.

---

## Requirements

- **CMake** 3.16+
- **C++17** compiler (MSVC, GCC, or Clang)
- **C99** compiler (for C examples)
- **Zero** third-party runtime dependencies

---

## Quick Start

### Clone, Configure, Build, and Test

```bash
git clone https://github.com/websitewideworld-cloud/PostalDecode.git
cd PostalDecode

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Run C Examples

After building with `POSTALDECODE_BUILD_EXAMPLES=ON` (default):

```bash
# Linux / macOS
./build/example_decode_gray_static
./build/example_decode_gray_shared
./build/example_decode_bars_static
./build/example_decode_bars_shared

# Windows (MSVC Release)
.\build\Release\example_decode_gray_static.exe
.\build\Release\example_decode_gray_shared.exe
.\build\Release\example_decode_bars_static.exe
.\build\Release\example_decode_bars_shared.exe
```

### Install Locally

```bash
cmake --install build --prefix ./install
```

---

## Usage Example (C99)

```c
#include "postaldecode/postaldecode.h"
#include <stdio.h>

void decode_buffer(const uint8_t* gray, int32_t width, int32_t height, int32_t stride) {
    printf("PostalDecode version: %s\n", postal_version());

    PostalContext* ctx = postal_create();
    if (!ctx) {
        return;
    }

    PostalDecodeOptions opts = {
        .struct_size = sizeof(PostalDecodeOptions),
        .format = POSTAL_FORMAT_AUTO,
        .roi_x = 0,
        .roi_y = 0,
        .roi_width = 0,
        .roi_height = 0,
        .try_rotations = 1
    };

    PostalResultList results = { NULL, 0 };
    PostalStatus status = postal_decode_gray(ctx, gray, width, height, stride, &opts, &results);

    if (status == POSTAL_OK) {
        for (int32_t i = 0; i < results.count; ++i) {
            const PostalResult* r = &results.results[i];
            printf("Format=%d Payload=%s CheckValid=%d Confidence=%.2f Rotation=%d\n",
                   (int)r->format, r->payload, r->check_digit_valid,
                   r->confidence, r->orientation_deg);
        }
    } else {
        printf("Decode failed with status %d\n", (int)status);
    }

    postal_free_results(&results);
    postal_destroy(ctx);
}
```

---

## CMake Options & Integration

| Option | Default | Description |
| :--- | :---: | :--- |
| `POSTALDECODE_BUILD_SHARED` | `ON` | Build shared library |
| `POSTALDECODE_BUILD_STATIC` | `ON` | Build static library |
| `POSTALDECODE_BUILD_TESTS` | `ON` | Build unit, integration, and false-positive test suites |
| `POSTALDECODE_BUILD_EXAMPLES` | `ON` | Build C99 example executables |
| `POSTALDECODE_ENABLE_SANITIZERS` | `OFF` | Enable ASan/UBSan on supported compilers |

### FetchContent Example

```cmake
include(FetchContent)
FetchContent_Declare(
    postaldecode
    GIT_REPOSITORY https://github.com/websitewideworld-cloud/PostalDecode.git
    GIT_TAG        v1.0.0
)
FetchContent_MakeAvailable(postaldecode)
```

---

## Public C API Reference

All public functions are declared in [`include/postaldecode/postaldecode.h`](include/postaldecode/postaldecode.h):

| Function | Purpose |
| :--- | :--- |
| `postal_version()` | Returns the library semantic version string (`"1.0.0"`) |
| `postal_create()` | Creates a new independent `PostalContext` |
| `postal_destroy(ctx)` | Destroys a `PostalContext` (safe on `NULL`) |
| `postal_decode_gray(ctx, pixels, w, h, stride, opts, out_results)` | Decodes barcodes from an 8-bit grayscale buffer |
| `postal_decode_bars(ctx, format, bars, bar_count, out_result)` | Decodes a pre-extracted sequence of `PostalBarState` values |
| `postal_free_results(results)` | Frees memory allocated inside `PostalResultList` (safe on `NULL`) |

---

## Project Structure

```text
PostalDecode/
├── .github/workflows/ci.yml    # Windows MSVC & Ubuntu GCC + ASan/UBSan CI
├── cmake/                      # CMake package config template
├── docs/                       # Architecture, integration, formats, and testing guides
├── examples/c/                 # C99 grayscale and bar-sequence examples
├── include/postaldecode/       # Public C99 API headers (postaldecode.h, types.h)
├── src/
│   ├── api/                    # C ABI entry points and exception containment
│   ├── classification/         # 2-state and 4-state bar classifiers
│   ├── core/                   # Decoder context implementation
│   ├── detection/              # Bar band localization
│   ├── formats/                # 9 isolated postal barcode decoders
│   ├── image/                  # Grayscale binarization and rotation
│   └── validation/             # Checksum helpers
└── tests/                      # Unit, integration, and false-positive tests
```

---

## Documentation

| Document | Description |
| :--- | :--- |
| [Integration Guide](docs/INTEGRATION_GUIDE.md) | Camera, gallery, alpha handling, C API, and Flutter/Dart FFI integration |
| [Supported Formats](docs/SUPPORTED_FORMATS.md) | Symbology specifications, bar counts, checksums, and known limitations |
| [Architecture](docs/ARCHITECTURE.md) | Internal pipeline design and module layout |
| [Testing](docs/TESTING.md) | Build, CTest, and verification procedures |
| [Changelog](CHANGELOG.md) | Version history and post-`v1.0.0` updates on `main` |
| [Contributing](CONTRIBUTING.md) | Prerequisites, coding guidelines, and PR checklist |
| [Security Policy](SECURITY.md) | Supported versions and private vulnerability reporting |

---

## Known Limitations

- **DAFT** (`D/A/F/T` generic 4-state bar notation) is not a postal authority symbology and is intentionally unsupported.
- **Arbitrary Skew & Perspective** — Native image decoding handles `0°`, `90°`, `180°`, and `270°` rotations only; arbitrary-angle deskewing and perspective correction are not implemented.
- **KIX Orientation** — Because KIX has no start/stop bars or checksum, `POSTAL_FORMAT_AUTO` may return both `0°` and `180°` candidates.
- **Platform CI** — Verified continuously on Windows (MSVC Release, static & shared) and Ubuntu (GCC Release, ASan+UBSan, CMake install/downstream consumer). Android (`arm64-v8a`) has been tested via Dart/Flutter FFI.

---

## Contributing

Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

To report a security vulnerability privately, see [SECURITY.md](SECURITY.md).

---

## License

Licensed under the [Apache License, Version 2.0](LICENSE). See [NOTICE](NOTICE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for attribution details.
