#ifndef POSTALDECODE_TYPES_H
#define POSTALDECODE_TYPES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(POSTALDECODE_STATIC)
    #define POSTAL_API
  #elif defined(POSTALDECODE_EXPORTS)
    #define POSTAL_API __declspec(dllexport)
  #else
    #define POSTAL_API __declspec(dllimport)
  #endif
  #define POSTAL_CALL __cdecl
#else
  #if defined(__GNUC__) && __GNUC__ >= 4
    #define POSTAL_API __attribute__((visibility("default")))
  #else
    #define POSTAL_API
  #endif
  #define POSTAL_CALL
#endif

/** Opaque decoder context handle. */
typedef struct PostalContext PostalContext;

/** Supported postal barcode formats (Phase 1: POSTNET and PLANET). */
typedef enum PostalFormat {
    POSTAL_FORMAT_UNKNOWN = 0,
    POSTAL_FORMAT_AUTO    = 1,
    POSTAL_FORMAT_POSTNET = 2,
    POSTAL_FORMAT_PLANET  = 3,
    POSTAL_FORMAT_RM4SCC     = 4,
    POSTAL_FORMAT_KIX        = 5,
    POSTAL_FORMAT_JAPAN_POST = 6,
    POSTAL_FORMAT_IMB        = 7,
    POSTAL_FORMAT_AUSPOST    = 8,
    POSTAL_FORMAT_MAILMARK   = 9,
    POSTAL_FORMAT_KOREA_POST = 10
} PostalFormat;

/** Bar state values for low-level bar-pattern decoding. */
typedef enum PostalBarState {
    POSTAL_BAR_SHORT     = 0,
    POSTAL_BAR_TALL      = 1,
    POSTAL_BAR_TRACKER   = 2,
    POSTAL_BAR_ASCENDER  = 3,
    POSTAL_BAR_DESCENDER = 4,
    POSTAL_BAR_FULL      = 5
} PostalBarState;

/** Status and error codes returned by PostalDecode functions. */
typedef enum PostalStatus {
    POSTAL_OK                     = 0,
    POSTAL_ERR_INVALID_ARGUMENT   = -1,
    POSTAL_ERR_OUT_OF_MEMORY      = -2,
    POSTAL_ERR_NOT_FOUND          = -3,
    POSTAL_ERR_INVALID_FORMAT     = -4,
    POSTAL_ERR_CHECKSUM_FAILED    = -5,
    POSTAL_ERR_UNSUPPORTED_FORMAT = -6,
    POSTAL_ERR_INTERNAL           = -7
} PostalStatus;

/** Scanning speed/thoroughness mode for postal_decode_gray(). */
typedef enum PostalScanMode {
    POSTAL_SCAN_MODE_DEFAULT  = 0, /**< Backward-compatible default (fast path + adaptive fallback) */
    POSTAL_SCAN_MODE_FAST     = 1, /**< Low-latency single-pass global threshold (ideal for live camera) */
    POSTAL_SCAN_MODE_BALANCED = 2, /**< Fast path first, then adaptive threshold and remaining rotations */
    POSTAL_SCAN_MODE_ROBUST   = 3  /**< Extensive search including adaptive threshold and skew tolerance */
} PostalScanMode;

/** Optional decoding configuration. Pass NULL for defaults. */
typedef struct PostalDecodeOptions {
    uint32_t struct_size;     /**< Must be legacy size (28) or sizeof(PostalDecodeOptions) */
    PostalFormat format;      /**< Target format or POSTAL_FORMAT_AUTO */
    int32_t roi_x;            /**< Region of interest X (0 = full image) */
    int32_t roi_y;            /**< Region of interest Y (0 = full image) */
    int32_t roi_width;        /**< Region of interest width (0 = full image) */
    int32_t roi_height;       /**< Region of interest height (0 = full image) */
    int32_t try_rotations;    /**< Non-zero to attempt 0/90/180/270 degree orientations */
    /* Extended fields (v1.1+, read only when struct_size >= 44): */
    int32_t rotation_hint_deg;/**< Preferred starting orientation: 0, 90, 180, or 270 */
    int32_t max_results;      /**< 0 = search all orientations; >0 = stop once max_results found */
    int32_t scan_mode;        /**< PostalScanMode value (0 = POSTAL_SCAN_MODE_DEFAULT) */
    int32_t pixel_stride;     /**< Horizontal pixel stride in bytes (0 or 1 = tightly packed) */
    /* Extended fields (v1.2+, read only when struct_size >= sizeof(PostalDecodeOptions)): */
    int32_t try_invert;       /**< 0 = auto (fallback in DEFAULT/BALANCED/ROBUST), 1 = force on, -1 = disable */
    int32_t try_downscale;    /**< 0 = auto (large images in DEFAULT/BALANCED/ROBUST), 1 = force on, -1 = disable */
} PostalDecodeOptions;

/** Decoded postal barcode result. */
typedef struct PostalResult {
    PostalFormat format;      /**< Detected symbology */
    char payload[64];         /**< Null-terminated decoded ASCII payload */
    int32_t payload_length;   /**< Length of payload excluding null terminator */
    int32_t check_digit_valid;/**< 1 if check digit validated, 0 otherwise */
    float confidence;         /**< Confidence score in [0.0, 1.0] */
    int32_t orientation_deg;  /**< Detected orientation: 0, 90, 180, or 270 */
} PostalResult;

/** List of decoded results returned by postal_decode_gray(). */
typedef struct PostalResultList {
    PostalResult* results;    /**< Heap-allocated array of results (owned by library) */
    int32_t count;            /**< Number of valid results */
} PostalResultList;

#ifdef __cplusplus
}
#endif

#endif /* POSTALDECODE_TYPES_H */
