# PostalDecode Integration Guide (v1.0.0)

## 1. What PostalDecode Is
**PostalDecode** is a standalone, 100% offline C/C++ postal barcode decoding library with a stable C99-compatible public API/ABI, a C++17 internal implementation, and **zero third-party runtime dependencies**.

- **Current Version**: `1.0.0` (`postal_version()` returns `"1.0.0"`).
- **Integration**: C, C++, Dart/Flutter FFI, Android NDK, and any language with C ABI bindings.

---

## 2. Supported Postal Formats
1. **USPS POSTNET** (`POSTAL_FORMAT_POSTNET = 2`): 5-digit ZIP, 9-digit ZIP+4, and 11-digit Delivery Point variants (32/52/62 bars; Mod-10 check).
2. **USPS PLANET** (`POSTAL_FORMAT_PLANET = 3`): 12-digit and 14-digit variants (62/72 bars; Mod-10 check).
3. **Royal Mail RM4SCC** (`POSTAL_FORMAT_RM4SCC = 4`): 4-state; start/stop framing; row/column Mod-6 checksums.
4. **PostNL KIX** (`POSTAL_FORMAT_KIX = 5`): 4-state; no start/stop framing; no checksum (`check_digit_valid = 0`). May return both `0°` and `180°` candidates.
5. **Japan Post Customer Barcode** (`POSTAL_FORMAT_JAPAN_POST = 6`): 67 bars; Mod-19 checksum.
6. **USPS Intelligent Mail Barcode (IMb)** (`POSTAL_FORMAT_IMB = 7`): 65 bars; 20/25/29/31-digit payloads; CRC-11 (`0xF35`).
7. **Australia Post 4-State** (`POSTAL_FORMAT_AUSPOST = 8`): 37/52/67 bars; FCC + DPID (N-table) + Customer Info (C-table); GF(64) Reed-Solomon.
8. **Royal Mail Mailmark 4-State** (`POSTAL_FORMAT_MAILMARK = 9`): 66-bar Barcode C and 78-bar Barcode L; GF(32) Reed-Solomon (`0x25`).
9. **Korean Postal Authority Code** (`POSTAL_FORMAT_KOREA_POST = 10`): Legacy 6-digit + Mod-10 check digit (7 digits total); 3-of-5 positional bar/space encoding.

*(Note: POSTNET 5/9/11 and PLANET 12/14 are payload-length variants, not separate symbologies.)*

---

## 3. Architecture
```text
Frontend (Camera / Gallery)
  -> Image capture or file selection
  -> Encoded image decoding (JPEG/PNG/GIF/WebP/BMP) or YUV420 Y-plane extraction
  -> Alpha compositing onto white + 8-bit grayscale conversion
  -> PostalDecode C API (postal_decode_gray / postal_decode_bars)
  -> Native decoding (Otsu binarization, 0/90/180/270° rotation, band detection, decoding)
  -> Result extraction & postal_free_results()
  -> Frontend display & business validation
```

---

## 4. Image Input Requirements (`postal_decode_gray`)
- **Pixel Format**: 8-bit unsigned grayscale (`uint8_t`, 1 byte per pixel, `0` = black, `255` = white). Encoded files (JPEG, PNG, GIF, WebP, BMP) must be decoded by the frontend first.
- **Dimensions & Stride**: `width > 0`, `height > 0`, `stride >= width` (bytes per row).
- **Alpha Transparency**: Transparent backgrounds **must** be composited onto a white `(255, 255, 255)` background before grayscale conversion. Converting transparent black `(0, 0, 0, 0)` directly to grayscale produces black `(0)` pixels that merge with barcode bars.
- **Orientation**: `0°`, `90°`, `180°`, and `270°` rotations are handled natively when `try_rotations = 1`. Arbitrary-angle deskewing and perspective correction are **not** implemented.
- **Enhancement**: Avoid sharpening, morphological operations, or aggressive resizing that distort narrow bars or four-state bar heights.

---

## 5. Camera Integration
1. Request camera permission and initialize `CameraController` with `ResolutionPreset.high` and `ImageFormatGroup.yuv420`.
2. In the image stream callback, throttle frame processing (e.g., every 250–350 ms) and guard against overlapping decodes.
3. Use **Plane 0** (`image.planes[0]`) of YUV420 directly as 8-bit grayscale luminance, passing `plane.bytesPerRow` as `stride` (no RGB conversion needed).
4. Copy `plane.bytes` before passing to a background isolate, and **use a top-level function** for `Isolate.run` so `State` / `BuildContext` is never captured.
5. Free native results with `postal_free_results()` and destroy the context with `postal_destroy()`.

---

## 6. Gallery Integration
1. Pick the image file and decode it in a background isolate (using a top-level function).
2. Apply EXIF orientation (`bakeOrientation`).
3. If `hasAlpha`, composite onto white `(255, 255, 255)` before computing 8-bit luminance (`0.299 R + 0.587 G + 0.114 B`).
4. Pass `stride = width` and the contiguous `width * height` buffer to `postal_decode_gray()`.

---

## 7. C API Example
```c
#include "postaldecode/postaldecode.h"
#include <stdio.h>

void decode_example(const uint8_t* gray, int32_t w, int32_t h, int32_t stride) {
    printf("PostalDecode version: %s\n", postal_version());
    PostalContext* ctx = postal_create();
    if (!ctx) return;

    PostalDecodeOptions opts = {
        .struct_size = sizeof(PostalDecodeOptions),
        .format = POSTAL_FORMAT_AUTO,
        .roi_x = 0, .roi_y = 0, .roi_width = 0, .roi_height = 0,
        .try_rotations = 1
    };
    PostalResultList results = {0};
    PostalStatus st = postal_decode_gray(ctx, gray, w, h, stride, &opts, &results);
    if (st == POSTAL_OK) {
        for (int32_t i = 0; i < results.count; ++i) {
            printf("Format=%d Payload=%s Check=%d\n",
                   results.results[i].format,
                   results.results[i].payload,
                   results.results[i].check_digit_valid);
        }
    }
    postal_free_results(&results);
    postal_destroy(ctx);
}
```

---

## 8. Flutter / Dart FFI Integration
- Always allocate native buffers (`calloc<Uint8>(pixels.length)`), copy pixels, call `postal_decode_gray()`, read `PostalResultListNative` **before** calling `postal_free_results()`, and free all `calloc` pointers in a `finally` block.
- **Critical Isolate Rule**: Never call `Isolate.run(() => _instanceOrStaticMethod(...))` inside a `State` class method; Dart closures created inside a `State` instance capture `this` (`WidgetsFlutterBinding`), throwing `Illegal argument in isolate message`. Always invoke a **top-level** function.

---

## 9. Understanding Results & Status Codes
- `POSTAL_OK (0)`: At least one valid barcode decoded.
- `POSTAL_ERR_INVALID_ARGUMENT (-1)`: Null pointer, invalid dimensions/stride, or `struct_size` mismatch.
- `POSTAL_ERR_OUT_OF_MEMORY (-2)`: Native allocation failed.
- `POSTAL_ERR_NOT_FOUND (-3)`: No supported barcode found in the image.
- `POSTAL_ERR_INVALID_FORMAT (-4)` / `POSTAL_ERR_CHECKSUM_FAILED (-5)`: Returned by `postal_decode_bars()` for explicit format mismatches or checksum failures.
- `POSTAL_ERR_UNSUPPORTED_FORMAT (-6)`: Unknown `PostalFormat` value.
- `POSTAL_ERR_INTERNAL (-7)`: Unexpected internal error contained at the C ABI boundary.

---

## 10. Troubleshooting
- **`POSTAL_ERR_INTERNAL (-7)` in Flutter**: Check for an `Isolate.run` closure capturing `State` / `BuildContext`.
- **`POSTAL_ERR_NOT_FOUND (-3)` on transparent PNG/GIF**: Ensure alpha is composited onto white before grayscale conversion.
- **KIX returns 2 results (`0°` and `180°`)**: Expected behavior; KIX has no start/stop bars or checksum.

---

## 11. Integration Checklist
- [ ] `opts.struct_size == sizeof(PostalDecodeOptions)`
- [ ] Transparent images composited onto white
- [ ] `stride >= width` in bytes
- [ ] `postal_free_results()` and `postal_destroy()` called on every path
- [ ] `Isolate.run` uses a top-level function

---

## 12. Platform Integration Notes
- **Verified in CI**: Windows (MSVC Release, static & shared) and Ubuntu (GCC Release, ASan+UBSan, CMake install/downstream consumer).
- **Verified on Device**: Android (`arm64-v8a`, POCO M2 Pro) via Flutter FFI (`flutter_test_app`).
- Other platforms (iOS, macOS, Web) are supported by the portable C99/C++17 codebase but have not been tested in this repository's CI.
