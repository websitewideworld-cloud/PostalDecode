# Project Status

## Project Purpose & Scope
**PostalDecode** is a lightweight, cross-platform, 100% offline C/C++ library for decoding postal barcodes with a stable C99-compatible public API/ABI, C++17 internal implementation, and zero third-party runtime dependencies.

## Repository State
- **GitHub Repository**: `websitewideworld-cloud/PostalDecode`
- **Local Path**: `C:\barcode_Scan`
- **Current Branch**: `main`
- **Latest Known Commit**: `333da60bc34d0376101fab3d886776eb3706000d` (`Add four-state barcode classification infrastructure`)

## Completed Development Phases
- **Phase 0**: Research — Complete.
- **Phase 1**: Foundation, C API, POSTNET, and PLANET — Complete (verified passing on CI at commit `9d90a57`).

## Current Implementation Status
- **Phase 2A** (Shared four-state classification infrastructure): Implemented in `src/classification/four_state.hpp` / `src/classification/four_state.cpp` with unit tests in `tests/unit/test_four_state.cpp`. Local fix for the `postaldecode_tests_shared` linker failure has been applied in `CMakeLists.txt` and `tests/unit/test_main.cpp` (pending commit/push and CI verification).

## Known CI Failures
- **Run `48020842718`** (commit `333da60bc34d0376101fab3d886776eb3706000d`):
  - **Windows (MSVC)** and **Ubuntu (GCC + Sanitizers)** both fail during `Build static and shared libraries (Release)` when linking `postaldecode_tests_shared`.
  - **Error**: Unresolved symbol `postaldecode::classification::classify_four_state(...)` because `postaldecode` is built as a shared library with `CXX_VISIBILITY_PRESET hidden` and `classify_four_state` is an internal C++ symbol not exported across the shared library boundary.
  - **Status**: Unresolved.

## Outstanding Blockers
- Phase 2A CI failure on `postaldecode_tests_shared` must be resolved and verified green before proceeding to Phase 2B.

## Current Authorized Task
- Repository setup, CI inspection, and creation of permanent project documentation (`AGENTS.md` and `docs/*.md`). No source code, build configuration, or test changes authorized.

## Next Approval Gate
- User approval to fix the Phase 2A `postaldecode_tests_shared` linker failure (and subsequently commit/push).
- Separate user approval required before starting Phase 2B (RM4SCC).
