import 'dart:typed_data';
import 'package:flutter_test/flutter_test.dart';
import 'package:image/image.dart' as img;
import 'package:postaldecode_test_app/src/image_prep.dart';

void main() {
  test('RGBA PNG alpha compositing onto white', () {
    final im = img.Image(width: 4, height: 1, numChannels: 4);
    im.setPixelRgba(0, 0, 0, 0, 0, 0);     // Fully transparent black -> white (255)
    im.setPixelRgba(1, 0, 0, 0, 0, 255);   // Fully opaque black -> black (0)
    im.setPixelRgba(2, 0, 255, 255, 255, 255); // Opaque white -> white (255)
    im.setPixelRgba(3, 0, 0, 0, 0, 128);   // Half-transparent black -> ~127

    final png = Uint8List.fromList(img.encodePng(im));
    final res = prepareGrayscaleImage(png);

    expect(res.width, 4);
    expect(res.height, 1);
    expect(res.stride, 4);
    expect(res.pixels.length, 4);
    expect(res.pixels[0], 255);
    expect(res.pixels[1], 0);
    expect(res.pixels[2], 255);
    expect(res.pixels[3], inInclusiveRange(125, 130));
  });

  test('Opaque RGB PNG preserves black and white', () {
    final im = img.Image(width: 2, height: 2, numChannels: 3);
    im.setPixelRgb(0, 0, 0, 0, 0);
    im.setPixelRgb(1, 0, 255, 255, 255);
    im.setPixelRgb(0, 1, 255, 255, 255);
    im.setPixelRgb(1, 1, 0, 0, 0);

    final png = Uint8List.fromList(img.encodePng(im));
    final res = prepareGrayscaleImage(png);

    expect(res.pixels, equals([0, 255, 255, 0]));
  });

  test('JPEG decodes to valid grayscale buffer', () {
    final im = img.Image(width: 8, height: 4, numChannels: 3);
    img.fill(im, color: img.ColorRgb8(255, 255, 255));
    im.setPixelRgb(0, 0, 0, 0, 0);
    final jpg = Uint8List.fromList(img.encodeJpg(im));
    final res = prepareGrayscaleImage(jpg);

    expect(res.width, 8);
    expect(res.height, 4);
    expect(res.stride, 8);
    expect(res.pixels.length, 32);
  });

  test('Invalid image bytes throw FormatException', () {
    expect(
      () => prepareGrayscaleImage(Uint8List.fromList([1, 2, 3, 4])),
      throwsFormatException,
    );
  });
}
