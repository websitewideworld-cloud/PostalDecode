# Changelog

All notable changes to PostalDecode are documented in this file.

## Unreleased on `main` (Post-`v1.0.0` Tag)

### Added
- **Korean Postal Authority Code** (`POSTAL_FORMAT_KOREA_POST = 10`): Legacy 6-digit + Mod-10 check digit (7-digit output) with dedicated positional 3-of-5 grayscale extractor and unit tests (`bbeaa79`, `5c63a8b`).
- **Royal Mail Mailmark 4-State** (`POSTAL_FORMAT_MAILMARK = 9`): Barcode C (66 bars) and Barcode L (78 bars) decoding, GF(32) Reed-Solomon validation, Consolidated Data Value (CDV) reconstruction, and 6-pattern postcode offset decoding (`bbeaa79`, `7f04687`, `6f60824`, `8b64e03`).
- **Documentation**: Added [docs/INTEGRATION_GUIDE.md](docs/INTEGRATION_GUIDE.md) (`ea35ee1`), [docs/SUPPORTED_FORMATS.md](docs/SUPPORTED_FORMATS.md), [SECURITY.md](SECURITY.md), and [CONTRIBUTING.md](CONTRIBUTING.md).

### Fixed
- **Australia Post**: Corrected stop-bar validation from `(3, 1)` (`TA`) to `(1, 3)` (`AT`) and updated pipeline test fixture (`c0f6e37`, `8f68ffb`).
- **Version Metadata**: Updated `CMakeLists.txt` `project(VERSION 1.0.0)` and `postal_version()` to return `"1.0.0"` (`d205e3a`).
- **Japan Post**: Corrected `kJapanPostTable` triplet mapping and added regression tests (`f1840e5`).
- **KIX Small-Image Detection**: Lowered `locate_bar_bands()` minimum bar count from `30` to `20` to support 28-bar KIX symbols (`f42d2ca`).

## [1.0.0] - Initial Release (`v1.0.0` tag at `467c347`)
- Initial stable release supporting 7 postal symbologies: USPS POSTNET, USPS PLANET, USPS Intelligent Mail (IMb), Australia Post 4-State, Royal Mail RM4SCC, PostNL KIX, and Japan Post Customer Barcode.
- C99-compatible public API/ABI, C++17 internal implementation, CMake install/export, and GitHub Actions CI (Windows MSVC & Ubuntu GCC + ASan/UBSan).
