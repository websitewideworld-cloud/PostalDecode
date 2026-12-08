# Project Status

## Project Purpose & Scope
**PostalDecode** is a lightweight, cross-platform, 100% offline C/C++ library for decoding postal barcodes with a stable C99-compatible public API/ABI, C++17 internal implementation, and zero third-party runtime dependencies.

## Repository State
- **GitHub Repository**: `websitewideworld-cloud/PostalDecode`
- **Local Path**: `C:\barcode_Scan`
- **Current Branch**: `main`
- **Latest Known Commit**: `e0c427e4855e9660c21ede92659d787372eca24b` (`Fix shared library test target linkage`)

## Completed Development Phases
- **Phase 0**: Research — Complete.
- **Phase 1**: Foundation, C API, POSTNET, and PLANET — Complete (verified passing on CI at commit `9d90a57`).
- **Phase 2A**: Shared four-state classification infrastructure — Complete (verified passing on CI at commit `e0c427e`, Run `48023964689`).

## Current Implementation Status
- **Phase 2B** (Royal Mail RM4SCC): Implemented in `src/formats/rm4scc/rm4scc_decoder.hpp` / `src/formats/rm4scc/rm4scc_decoder.cpp` with unit tests in `tests/unit/test_rm4scc.cpp`. Pending CI verification.

## Known CI Failures
- None.

## Outstanding Blockers
- None.

## Current Authorized Task
- Phase 2A fix committed, pushed, and verified on CI.

## Next Approval Gate
- User approval required before starting Phase 2B (RM4SCC).
