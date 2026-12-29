# PostalDecode Flutter Test App

A single-page Flutter testing application for the officially released **PostalDecode v1.0.0** native C/C++ library.

## Native Dependency (GitHub `v1.0.0`)
This app does **not** copy PostalDecode source files or headers. Instead, `android/app/src/main/cpp/CMakeLists.txt` uses CMake `FetchContent` to retrieve PostalDecode directly from GitHub at the pinned `v1.0.0` commit:

- **Repository**: `https://github.com/websitewideworld-cloud/PostalDecode.git`
- **Pinned Commit**: `467c3477bbf5d4ba696ab5d6cbee77d8024be3c2` (`v1.0.0`)

## Prerequisites
- Flutter SDK (`3.41+`)
- Android SDK & NDK
- Git & CMake (via Android Studio / Android SDK)

## Run & Build
```powershell
cd C:\barcode_Scan\flutter_test_app
flutter pub get
flutter analyze
flutter test
flutter build apk --debug
```

## Known PostalDecode v1.0.0 Limitations
- Arbitrary-angle deskewing and perspective correction are not implemented.
- Proprietary Australia Post customer-information encodings are not supported.
