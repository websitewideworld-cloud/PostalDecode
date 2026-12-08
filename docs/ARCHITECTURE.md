# Architecture

This document describes the **currently implemented** architecture of PostalDecode based on source and build inspection.

## 1. Public C API & ABI
- **Headers**: [include/postaldecode/postaldecode.h](file:///c:/barcode_Scan/include/postaldecode/postaldecode.h), [include/postaldecode/types.h](file:///c:/barcode_Scan/include/postaldecode/types.h)
- **Standard**: C99-compatible (`CMAKE_C_STANDARD 99`), `extern "C"` linkage, `POSTAL_API` / `POSTAL_CALL` visibility and calling-convention macros.
- **Functions**:
  - `postal_version()`
  - `postal_create()` / `postal_destroy()`
  - `postal_decode_gray()`
  - `postal_decode_bars()`
  - `postal_free_results()`
- **Implemented Formats (`PostalFormat`)**: `POSTAL_FORMAT_UNKNOWN`, `POSTAL_FORMAT_AUTO`, `POSTAL_FORMAT_POSTNET`, `POSTAL_FORMAT_PLANET`.
- **Exception Containment**: Implemented in `src/api/postaldecode_api.cpp` at the C ABI boundary.

## 2. Internal C++17 Implementation
- **Standard**: C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`).
- **Modules**:
  - **Context Management**: `src/core/context.hpp`, `src/core/context.cpp` (opaque `PostalContext`; independent contexts are thread-safe).
  - **Image Processing**: `src/image/grayscale.hpp`, `src/image/grayscale.cpp` (8-bit grayscale buffer handling, ROI, rotation).
  - **Barcode Localization**: `src/detection/locator.hpp`, `src/detection/locator.cpp` (bar band localization and `BarGeometry` extraction).
  - **Two-State Classification**: `src/classification/two_state.hpp`, `src/classification/two_state.cpp` (short/tall bar classification for POSTNET/PLANET).
  - **Four-State Classification**: `src/classification/four_state.hpp`, `src/classification/four_state.cpp` (shared tracker/ascender/descender/full classification infrastructure; no format decoders wired yet).
  - **Validation**: `src/validation/checksum.hpp`, `src/validation/checksum.cpp` (Mod-10 check digit validation).
  - **Format Decoders**:
    - `src/formats/postnet/postnet_decoder.hpp`, `src/formats/postnet/postnet_decoder.cpp`
    - `src/formats/planet/planet_decoder.hpp`, `src/formats/planet/planet_decoder.cpp`

## 3. CMake Targets
Defined in [CMakeLists.txt](file:///c:/barcode_Scan/CMakeLists.txt):
- `postaldecode` (SHARED): Built with `POSTALDECODE_EXPORTS`, `C_VISIBILITY_PRESET hidden`, `CXX_VISIBILITY_PRESET hidden`, `VISIBILITY_INLINES_HIDDEN ON`.
- `postaldecode_static` (STATIC): Built with `POSTALDECODE_STATIC`.
- `postaldecode_tests_static` / `postaldecode_tests_shared`: Test executables.
- `example_decode_gray_static` / `example_decode_gray_shared` / `example_decode_bars_static` / `example_decode_bars_shared`: C99 example executables.

## 4. Memory Ownership & Error Handling
- `pixels` passed to `postal_decode_gray()` is caller-owned.
- `PostalResultList` returned by `postal_decode_gray()` is library-allocated and must be freed by the caller via `postal_free_results()`.
- Errors are reported via `PostalStatus` (`POSTAL_OK` = 0, negative values for errors).

## 5. Test Structure
- `tests/unit/test_main.cpp`
- `tests/unit/test_postnet.cpp`
- `tests/unit/test_planet.cpp`
- `tests/unit/test_four_state.cpp`
- `tests/integration/test_pipeline.cpp`
- `tests/false_positives/test_false_positives.cpp`

## 6. Platform Support & Dependency Restrictions
- **Platforms**: Windows (MSVC) and Linux/Ubuntu (GCC, Clang).
- **Dependencies**: Zero third-party runtime dependencies; 100% offline operation.
