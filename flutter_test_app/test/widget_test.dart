import 'package:flutter_test/flutter_test.dart';
import 'package:postaldecode_test_app/main.dart';
import 'package:postaldecode_test_app/src/postaldecode_ffi.dart';

void main() {
  test('All seven PostalFormat display names are mapped', () {
    expect(PostalFormat.displayName(PostalFormat.postnet), 'US POSTNET');
    expect(PostalFormat.displayName(PostalFormat.planet), 'US PLANET');
    expect(PostalFormat.displayName(PostalFormat.imb), 'USPS Intelligent Mail Barcode (IMb)');
    expect(PostalFormat.displayName(PostalFormat.auspost), 'Australia Post 4-State');
    expect(PostalFormat.displayName(PostalFormat.rm4scc), 'Royal Mail RM4SCC');
    expect(PostalFormat.displayName(PostalFormat.kix), 'PostNL KIX');
    expect(PostalFormat.displayName(PostalFormat.japanPost), 'Japan Post Customer Barcode');
  });

  test('PostalStatus descriptions match C ABI codes', () {
    expect(PostalStatus.describe(PostalStatus.ok), 'POSTAL_OK (0)');
    expect(PostalStatus.describe(PostalStatus.errNotFound), contains('POSTAL_ERR_NOT_FOUND'));
    expect(PostalStatus.describe(PostalStatus.errChecksumFailed), contains('POSTAL_ERR_CHECKSUM_FAILED'));
  });

  testWidgets('Camera-first app renders initial loading state', (WidgetTester tester) async {
    await tester.pumpWidget(const PostalDecodeTestApp());
    expect(find.text('Starting PostalDecode Camera...'), findsOneWidget);
  });
}
