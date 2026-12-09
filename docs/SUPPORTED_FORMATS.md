# Supported Postal Barcode Formats

PostalDecode v1.0.0 supports **9** postal barcode symbologies. Payload-length variants (such as POSTNET 5/9/11, PLANET 12/14, and Mailmark C/L) are variants of their respective symbologies, not separate formats.

| # | Format | Postal Authority / Country | Type | Variants / Bar Counts | Validation / Checksum | Enum (`PostalFormat`) |
|---|---|---|---|---|---|---|
| 1 | **USPS POSTNET** | USPS (United States) | 2-state | 5-digit (32 bars), 9-digit (52 bars), 11-digit (62 bars) | Mod-10 check digit | `POSTAL_FORMAT_POSTNET` (`2`) |
| 2 | **USPS PLANET** | USPS (United States) | 2-state | 12-digit (62 bars), 14-digit (72 bars) | Mod-10 check digit | `POSTAL_FORMAT_PLANET` (`3`) |
| 3 | **Royal Mail RM4SCC** | Royal Mail (UK) | 4-state | Variable length alphanumeric | Row/Column Mod-6 checksums | `POSTAL_FORMAT_RM4SCC` (`4`) |
| 4 | **PostNL KIX** | PostNL (Netherlands) | 4-state | Variable length (4 bars/char; >= 20 bars in locator) | **None** (`check_digit_valid = 0`; may return `0°` and `180°` candidates) | `POSTAL_FORMAT_KIX` (`5`) |
| 5 | **Japan Post Customer Barcode** | Japan Post (Japan) | 4-state | 67 bars (20 chars + check) | Mod-19 check character (`CC8` = `FDT`), strict `CC4` filler validation | `POSTAL_FORMAT_JAPAN_POST` (`6`) |
| 6 | **USPS Intelligent Mail (IMb)** | USPS (United States) | 4-state | 65 bars (20/25/29/31-digit payloads) | 11-bit CRC-11 (`0xF35`) | `POSTAL_FORMAT_IMB` (`7`) |
| 7 | **Australia Post 4-State** | Australia Post (Australia) | 4-state | 37, 52, or 67 bars (`AT` start/stop) | GF(64) Reed-Solomon (up to 2-symbol correction) | `POSTAL_FORMAT_AUSPOST` (`8`) |
| 8 | **Royal Mail Mailmark 4-State** | Royal Mail (UK) | 4-state | Barcode C (66 bars, 22 chars), Barcode L (78 bars, 26 chars) | GF(32) Reed-Solomon (`0x25`) + 6-pattern postcode offset validation | `POSTAL_FORMAT_MAILMARK` (`9`) |
| 9 | **Korean Postal Authority Code** | Korea Post (South Korea) | Positional 3-of-5 | Legacy 6-digit + Mod-10 check (7 digits, 42 slots) | Mod-10 check digit | `POSTAL_FORMAT_KOREA_POST` (`10`) |

## Known Limitations
- **DAFT**: Generic 4-state bar notation (`D/A/F/T`) is **not** a postal authority symbology and is intentionally unsupported.
- **Arbitrary Skew / Perspective**: Native image decoding supports `0°`, `90°`, `180°`, and `270°` rotations; arbitrary-angle deskewing and perspective correction are not implemented.
- **KIX Orientation**: Because KIX has no start/stop bars or checksum, `AUTO` may return both `0°` and `180°` candidates.
