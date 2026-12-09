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

/** Optional decoding configuration. Pass NULL for defaults. */
typedef struct PostalDecodeOptions {
    uint32_t struct_size;     /**< Must be sizeof(PostalDecodeOptions) if non-NULL */
    PostalFormat format;      /**< Target format or POSTAL_FORMAT_AUTO */
    int32_t roi_x;            /**< Region of interest X (0 = full image) */
    int32_t roi_y;            /**< Region of interest Y (0 = full image) */
    int32_t roi_width;        /**< Region of interest width (0 = full image) */
    int32_t roi_height;       /**< Region of interest height (0 = full image) */
    int32_t try_rotations;    /**< Non-zero to attempt 0/90/180/270 degree orientations */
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
