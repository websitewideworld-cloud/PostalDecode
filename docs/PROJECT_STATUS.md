# Project Status

## Project Purpose & Scope
**PostalDecode** is a lightweight, cross-platform, 100% offline C/C++ library for decoding postal barcodes with a stable C99-compatible public API/ABI, C++17 internal implementation, and zero third-party runtime dependencies.

## Repository State
- **GitHub Repository**: `websitewideworld-cloud/PostalDecode`
- **Local Path**: `C:\barcode_Scan`
- **Current Branch**: `main`
- **Latest Known Commit**: `efe8d75bf7a89eb0c2e0e21699c54f089616641e` (`Fix IMb base-636 reconstruction and full 11-bit FCS verification`)

## Completed Development Phases
- **Phase 0**: Research — Complete.
- **Phase 1**: Foundation, C API, POSTNET, and PLANET — Complete (verified passing on CI at commit `9d90a57`).
- **Phase 2A**: Shared four-state classification infrastructure — Complete (verified passing on CI at commit `e0c427e`, Run `48023964689`).

- **Phase 4**: Australia Post 4-State Barcode — Complete (verified passing on CI at commit `eab5963`, Run `48026682327`).
- **Phase 5**: Stabilization and Release Preparation — Complete. All implemented phases (1, 2A, 2B, 2C, 2D, 3, 4, 5) are verified green on Windows MSVC and Ubuntu GCC + Sanitizers.

## Known CI Failures
- None.

## Outstanding Blockers
- None.

## Current Authorized Task
- Phase 2A fix committed, pushed, and verified on CI.

## Next Approval Gate
- User approval required before starting Phase 2B (RM4SCC).
