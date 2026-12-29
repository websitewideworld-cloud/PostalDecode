import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:postaldecode_test_app/src/postaldecode_ffi.dart';

List<int> _buildPostnetBars(String digits) {
  const table = [
    [1, 1, 0, 0, 0], [0, 0, 0, 1, 1], [0, 0, 1, 0, 1], [0, 0, 1, 1, 0], [0, 1, 0, 0, 1],
    [0, 1, 0, 1, 0], [0, 1, 1, 0, 0], [1, 0, 0, 0, 1], [1, 0, 0, 1, 0], [1, 0, 1, 0, 0],
  ];
  final bars = <int>[1];
  var sum = 0;
  for (var i = 0; i < digits.length; i++) {
    final d = int.parse(digits[i]);
    sum += d;
    bars.addAll(table[d]);
  }
  final chk = (10 - (sum % 10)) % 10;
  bars.addAll(table[chk]);
  bars.add(1);
  return bars;
}

List<int> _buildPlanetBars(String digits) {
  const table = [
    [0, 0, 1, 1, 1], [1, 1, 1, 0, 0], [1, 1, 0, 1, 0], [1, 1, 0, 0, 1], [1, 0, 1, 1, 0],
    [1, 0, 1, 0, 1], [1, 0, 0, 1, 1], [0, 1, 1, 1, 0], [0, 1, 1, 0, 1], [0, 1, 0, 1, 1],
  ];
  final bars = <int>[1];
  var sum = 0;
  for (var i = 0; i < digits.length; i++) {
    final d = int.parse(digits[i]);
    sum += d;
    bars.addAll(table[d]);
  }
  final chk = (10 - (sum % 10)) % 10;
  bars.addAll(table[chk]);
  bars.add(1);
  return bars;
}

(Uint8List, int, int) _render2State(List<int> bars, {int scale = 1, int bg = 255, int fg = 0}) {
  final pitch = 6 * scale;
  final barW = 3 * scale;
  final tallH = 24 * scale;
  final shortH = 10 * scale;
  final mx = 20 * scale;
  final my = 20 * scale;
  final w = mx * 2 + bars.length * pitch;
  final h = my * 2 + tallH;
  final img = Uint8List(w * h)..fillRange(0, w * h, bg);
  for (var i = 0; i < bars.length; i++) {
    final x0 = mx + i * pitch;
    final bh = bars[i] == 1 ? tallH : shortH;
    final y0 = my + (tallH - bh);
    for (var y = y0; y < y0 + bh; y++) {
      for (var x = x0; x < x0 + barW; x++) {
        img[y * w + x] = fg;
      }
    }
  }
  return (img, w, h);
}

(Uint8List, int, int) _rotate90(Uint8List src, int w, int h) {
  final outW = h;
  final outH = w;
  final dst = Uint8List(outW * outH);
  for (var y = 0; y < h; y++) {
    for (var x = 0; x < w; x++) {
      dst[x * outW + (h - 1 - y)] = src[y * w + x];
    }
  }
  return (dst, outW, outH);
}

bool _nativeLibraryAvailable() {
  if (Platform.environment['POSTALDECODE_FFI_TEST'] == '1') return true;
  try {
    PostalDecodeBindings.open();
    return true;
  } catch (_) {
    return false;
  }
}

void main() {
  final enabled = _nativeLibraryAvailable();

  test('Dart FFI loads PostalDecode and reports version 1.0.0', () {
    final bindings = PostalDecodeBindings.open();
    expect(bindings.version(), equals('1.0.0'));
  }, skip: !enabled ? 'Native PostalDecode library not present in host test path' : false);

  test('Dart FFI decodes POSTNET normal, 90-deg rotated, inverted, and 2x downscaled', () {
    final bindings = PostalDecodeBindings.open();
    final bars = _buildPostnetBars('12345');

    // Normal
    final (nImg, nw, nh) = _render2State(bars);
    final nOut = bindings.decodeGrayscale(pixels: nImg, width: nw, height: nh, stride: nw, maxResults: 1);
    expect(nOut.isSuccess, isTrue);
    expect(nOut.format, equals(PostalFormat.postnet));
    expect(nOut.payload, equals('12345'));

    // 90-degree rotated
    final (rImg, rw, rh) = _rotate90(nImg, nw, nh);
    final rOut = bindings.decodeGrayscale(pixels: rImg, width: rw, height: rh, stride: rw, maxResults: 1);
    expect(rOut.isSuccess, isTrue);
    expect(rOut.format, equals(PostalFormat.postnet));
    expect(rOut.payload, equals('12345'));

    // Inverted
    final (iImg, iw, ih) = _render2State(bars, bg: 20, fg: 235);
    final iOut = bindings.decodeGrayscale(pixels: iImg, width: iw, height: ih, stride: iw, maxResults: 1);
    expect(iOut.isSuccess, isTrue);
    expect(iOut.format, equals(PostalFormat.postnet));
    expect(iOut.payload, equals('12345'));

    // Downscaled 2x
    final (dImg, dw, dh) = _render2State(bars, scale: 2);
    final dOut = bindings.decodeGrayscale(
      pixels: dImg,
      width: dw,
      height: dh,
      stride: dw,
      maxResults: 1,
      tryDownscale: 1,
    );
    expect(dOut.isSuccess, isTrue);
    expect(dOut.format, equals(PostalFormat.postnet));
    expect(dOut.payload, equals('12345'));
  }, skip: !enabled ? 'Native PostalDecode library not present in host test path' : false);

  test('Dart FFI decodes PLANET and rejects blank images', () {
    final bindings = PostalDecodeBindings.open();
    final (pImg, pw, ph) = _render2State(_buildPlanetBars('40123456789'));
    final pOut = bindings.decodeGrayscale(pixels: pImg, width: pw, height: ph, stride: pw, maxResults: 1);
    expect(pOut.isSuccess, isTrue);
    expect(pOut.format, equals(PostalFormat.planet));
    expect(pOut.payload, equals('40123456789'));

    final blank = Uint8List(200 * 60)..fillRange(0, 200 * 60, 255);
    final bOut = bindings.decodeGrayscale(pixels: blank, width: 200, height: 60, stride: 200);
    expect(bOut.isSuccess, isFalse);
    expect(bOut.status, equals(PostalStatus.errNotFound));
  }, skip: !enabled ? 'Native PostalDecode library not present in host test path' : false);
}
