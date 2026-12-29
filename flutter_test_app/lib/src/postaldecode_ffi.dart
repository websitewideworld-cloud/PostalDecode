import 'dart:ffi';
import 'dart:io';
import 'dart:typed_data';
import 'package:ffi/ffi.dart';

/// Matches PostalFormat in include/postaldecode/types.h
abstract final class PostalFormat {
  static const int unknown = 0;
  static const int auto = 1;
  static const int postnet = 2;
  static const int planet = 3;
  static const int rm4scc = 4;
  static const int kix = 5;
  static const int japanPost = 6;
  static const int imb = 7;
  static const int auspost = 8;
  static const int mailmark = 9;
  static const int koreaPost = 10;

  static String displayName(int format) {
    switch (format) {
      case postnet:
        return 'US POSTNET';
      case planet:
        return 'US PLANET';
      case imb:
        return 'USPS Intelligent Mail Barcode (IMb)';
      case auspost:
        return 'Australia Post 4-State';
      case rm4scc:
        return 'Royal Mail RM4SCC';
      case kix:
        return 'PostNL KIX';
      case japanPost:
        return 'Japan Post Customer Barcode';
      case mailmark:
        return 'Royal Mail Mailmark 4-State';
      case koreaPost:
        return 'Korean Postal Authority Code';
      case auto:
        return 'Auto';
      default:
        return 'Unknown ($format)';
    }
  }
}

/// Matches PostalStatus in include/postaldecode/types.h
abstract final class PostalStatus {
  static const int ok = 0;
  static const int errInvalidArgument = -1;
  static const int errOutOfMemory = -2;
  static const int errNotFound = -3;
  static const int errInvalidFormat = -4;
  static const int errChecksumFailed = -5;
  static const int errUnsupportedFormat = -6;
  static const int errInternal = -7;

  static String describe(int status) {
    switch (status) {
      case ok:
        return 'POSTAL_OK (0)';
      case errInvalidArgument:
        return 'POSTAL_ERR_INVALID_ARGUMENT (-1)';
      case errOutOfMemory:
        return 'POSTAL_ERR_OUT_OF_MEMORY (-2)';
      case errNotFound:
        return 'POSTAL_ERR_NOT_FOUND (-3) — No barcode found';
      case errInvalidFormat:
        return 'POSTAL_ERR_INVALID_FORMAT (-4)';
      case errChecksumFailed:
        return 'POSTAL_ERR_CHECKSUM_FAILED (-5)';
      case errUnsupportedFormat:
        return 'POSTAL_ERR_UNSUPPORTED_FORMAT (-6)';
      case errInternal:
        return 'POSTAL_ERR_INTERNAL (-7)';
      default:
        return 'Unknown status ($status)';
    }
  }
}

/// Matches PostalScanMode in include/postaldecode/types.h
abstract final class PostalScanMode {
  static const int defaultMode = 0;
  static const int fast = 1;
  static const int balanced = 2;
  static const int robust = 3;
}

final class PostalDecodeOptionsNative extends Struct {
  @Uint32()
  external int structSize;
  @Int32()
  external int format;
  @Int32()
  external int roiX;
  @Int32()
  external int roiY;
  @Int32()
  external int roiWidth;
  @Int32()
  external int roiHeight;
  @Int32()
  external int tryRotations;
  @Int32()
  external int rotationHintDeg;
  @Int32()
  external int maxResults;
  @Int32()
  external int scanMode;
  @Int32()
  external int pixelStride;
  @Int32()
  external int tryInvert;
  @Int32()
  external int tryDownscale;
}

final class PostalResultNative extends Struct {
  @Int32()
  external int format;
  @Array(64)
  external Array<Uint8> payload;
  @Int32()
  external int payloadLength;
  @Int32()
  external int checkDigitValid;
  @Float()
  external double confidence;
  @Int32()
  external int orientationDeg;
}

final class PostalResultListNative extends Struct {
  external Pointer<PostalResultNative> results;
  @Int32()
  external int count;
}

typedef _PostalVersionC = Pointer<Utf8> Function();
typedef _PostalCreateC = Pointer<Void> Function();
typedef _PostalDestroyC = Void Function(Pointer<Void> ctx);
typedef _PostalDecodeGrayC = Int32 Function(
  Pointer<Void> ctx,
  Pointer<Uint8> pixels,
  Int32 width,
  Int32 height,
  Int32 stride,
  Pointer<PostalDecodeOptionsNative> opts,
  Pointer<PostalResultListNative> outResults,
);
typedef _PostalFreeResultsC = Void Function(Pointer<PostalResultListNative> results);

typedef _PostalVersionDart = Pointer<Utf8> Function();
typedef _PostalCreateDart = Pointer<Void> Function();
typedef _PostalDestroyDart = void Function(Pointer<Void> ctx);
typedef _PostalDecodeGrayDart = int Function(
  Pointer<Void> ctx,
  Pointer<Uint8> pixels,
  int width,
  int height,
  int stride,
  Pointer<PostalDecodeOptionsNative> opts,
  Pointer<PostalResultListNative> outResults,
);
typedef _PostalFreeResultsDart = void Function(Pointer<PostalResultListNative> results);

class DecodedBarcodeOutput {
  const DecodedBarcodeOutput({
    required this.status,
    required this.libraryVersion,
    this.format = PostalFormat.unknown,
    this.payload = '',
    this.checkDigitValid = false,
    this.confidence = 0.0,
    this.orientationDeg = 0,
    this.errorMessage,
  });

  final int status;
  final String libraryVersion;
  final int format;
  final String payload;
  final bool checkDigitValid;
  final double confidence;
  final int orientationDeg;
  final String? errorMessage;

  bool get isSuccess => status == PostalStatus.ok && payload.isNotEmpty;
}

class PostalDecodeBindings {
  PostalDecodeBindings._(DynamicLibrary lib)
      : _version = lib.lookupFunction<_PostalVersionC, _PostalVersionDart>('postal_version'),
        _create = lib.lookupFunction<_PostalCreateC, _PostalCreateDart>('postal_create'),
        _destroy = lib.lookupFunction<_PostalDestroyC, _PostalDestroyDart>('postal_destroy'),
        _decodeGray = lib.lookupFunction<_PostalDecodeGrayC, _PostalDecodeGrayDart>('postal_decode_gray'),
        _freeResults = lib.lookupFunction<_PostalFreeResultsC, _PostalFreeResultsDart>('postal_free_results');

  factory PostalDecodeBindings.open() {
    if (Platform.isIOS) {
      try {
        return PostalDecodeBindings._(DynamicLibrary.open('libpostaldecode.dylib'));
      } catch (_) {
        return PostalDecodeBindings._(DynamicLibrary.process());
      }
    }
    final libName = Platform.isAndroid || Platform.isLinux
        ? 'libpostaldecode.so'
        : Platform.isWindows
            ? 'postaldecode.dll'
            : 'libpostaldecode.dylib';
    return PostalDecodeBindings._(DynamicLibrary.open(libName));
  }

  final _PostalVersionDart _version;
  final _PostalCreateDart _create;
  final _PostalDestroyDart _destroy;
  final _PostalDecodeGrayDart _decodeGray;
  final _PostalFreeResultsDart _freeResults;

  String version() => _version().toDartString();

  DecodedBarcodeOutput decodeGrayscale({
    required Uint8List pixels,
    required int width,
    required int height,
    required int stride,
    int rotationHintDeg = 0,
    int maxResults = 0,
    int scanMode = PostalScanMode.defaultMode,
    int pixelStride = 1,
    int tryInvert = 0,
    int tryDownscale = 0,
  }) {
    final ver = version();
    final ctx = _create();
    if (ctx == nullptr) {
      return DecodedBarcodeOutput(
        status: PostalStatus.errOutOfMemory,
        libraryVersion: ver,
        errorMessage: 'Failed to create native PostalContext',
      );
    }

    final pixelPtr = calloc<Uint8>(pixels.length);
    final optsPtr = calloc<PostalDecodeOptionsNative>();
    final outListPtr = calloc<PostalResultListNative>();

    try {
      pixelPtr.asTypedList(pixels.length).setAll(0, pixels);
      optsPtr.ref.structSize = sizeOf<PostalDecodeOptionsNative>();
      optsPtr.ref.format = PostalFormat.auto;
      optsPtr.ref.roiX = 0;
      optsPtr.ref.roiY = 0;
      optsPtr.ref.roiWidth = 0;
      optsPtr.ref.roiHeight = 0;
      optsPtr.ref.tryRotations = 1;
      optsPtr.ref.rotationHintDeg = rotationHintDeg;
      optsPtr.ref.maxResults = maxResults;
      optsPtr.ref.scanMode = scanMode;
      optsPtr.ref.pixelStride = pixelStride;
      optsPtr.ref.tryInvert = tryInvert;
      optsPtr.ref.tryDownscale = tryDownscale;

      outListPtr.ref.results = nullptr;
      outListPtr.ref.count = 0;

      final status = _decodeGray(ctx, pixelPtr, width, height, stride, optsPtr, outListPtr);
      if (status == PostalStatus.ok && outListPtr.ref.count > 0 && outListPtr.ref.results != nullptr) {
        final first = outListPtr.ref.results[0];
        final len = first.payloadLength.clamp(0, 63);
        final bytes = List<int>.generate(len, (i) => first.payload[i]);
        return DecodedBarcodeOutput(
          status: status,
          libraryVersion: ver,
          format: first.format,
          payload: String.fromCharCodes(bytes),
          checkDigitValid: first.checkDigitValid != 0,
          confidence: first.confidence,
          orientationDeg: first.orientationDeg,
        );
      }

      return DecodedBarcodeOutput(
        status: status,
        libraryVersion: ver,
        errorMessage: PostalStatus.describe(status),
      );
    } finally {
      _freeResults(outListPtr);
      calloc.free(outListPtr);
      calloc.free(optsPtr);
      calloc.free(pixelPtr);
      _destroy(ctx);
    }
  }
}
