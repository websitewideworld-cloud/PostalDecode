import 'dart:typed_data';
import 'package:image/image.dart' as img;

class GrayscaleImageData {
  const GrayscaleImageData({
    required this.pixels,
    required this.width,
    required this.height,
    required this.stride,
  });

  final Uint8List pixels;
  final int width;
  final int height;
  final int stride;
}

/// Decodes an image buffer, applies EXIF orientation, composites any alpha
/// channel onto a white background, and returns an 8-bit grayscale buffer.
GrayscaleImageData prepareGrayscaleImage(Uint8List rawBytes) {
  final decoded = img.decodeImage(rawBytes);
  if (decoded == null) {
    throw const FormatException('Unsupported or invalid image file');
  }

  final oriented = img.bakeOrientation(decoded);
  final w = oriented.width;
  final h = oriented.height;
  final pixels = Uint8List(w * h);
  final hasAlpha = oriented.hasAlpha;
  final maxA = oriented.maxChannelValue.toDouble();

  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      final p = oriented.getPixel(x, y);
      final lum = 0.299 * p.r + 0.587 * p.g + 0.114 * p.b;
      if (hasAlpha && maxA > 0) {
        final alpha = (p.a / maxA).clamp(0.0, 1.0);
        pixels[y * w + x] = (lum * alpha + 255.0 * (1.0 - alpha)).round().clamp(0, 255);
      } else {
        pixels[y * w + x] = lum.round().clamp(0, 255);
      }
    }
  }

  return GrayscaleImageData(
    pixels: pixels,
    width: w,
    height: h,
    stride: w,
  );
}
