# CI History

Chronological record of actual GitHub Actions runs and failures for `websitewideworld-cloud/PostalDecode`.

---

## Phase 1

### 1. Initial Phase 1 & Stride-Padding / Band Detection Failure
- **Commit**: `5da52c4` (`Initial PostalDecode Phase 1 + GitHub Actions CI`) & `aab2b99` (`Fix POSTNET image band detection`)
- **Workflow Run IDs**: `48013192890` (FAIL), `48014328267` (FAIL)
- **Status**: Resolved in subsequent Phase 1 commits.
- **Details (Agent-reported / Historical)**:
  - POSTNET stride-padding detection failure; root cause identified as transition threshold in `locate_bar_bands()`.
  - Reported fix: lower transition threshold from 20 to 10.

### 2. POSTNET Rotation False Positive
- **Commit**: `72f4d29` (`Add POSTNET rotation failure diagnostics`) → `9d90a57` (`Fix POSTNET orientation false positives`)
- **Workflow Run IDs**: `48015462648` (FAIL) → `48018028373` (PASS)
- **URL**: `https://github.com/websitewideworld-cloud/PostalDecode/actions/runs/48018028373`
- **Details**:
  - Root cause: insufficient baseline-alignment validation in `two_state.cpp`.
  - **Independently Verified Fix**: Run `48018028373` on commit `9d90a57` completed with `success` on both Windows (MSVC) and Ubuntu (GCC + Sanitizers).

---

## Phase 2A

### 3. Shared Test Executable Unresolved Symbol (`classify_four_state`)
- **Commit SHA**: `333da60bc34d0376101fab3d886776eb3706000d`
- **Commit Message**: `Add four-state barcode classification infrastructure`
- **Workflow Run ID**: `48020842718`
- **URL**: `https://github.com/websitewideworld-cloud/PostalDecode/actions/runs/48020842718`
- **Operating Systems**: Windows (`windows-latest`, MSVC) and Ubuntu (`ubuntu-latest`, GCC)
- **Build Configuration**: Release (static + shared)
- **Failed Jobs**:
  - `Windows (MSVC)` (Job ID `147321246386`) — step `Build static and shared libraries (Release)` (exit code 1)
  - `Ubuntu (GCC + Sanitizers)` (Job ID `147321247067`) — step `Build static and shared libraries (Release)` (exit code 2)
- **Failed Target**: `postaldecode_tests_shared` (Note: `postaldecode_tests_static` linked successfully).
- **Relevant Log Excerpt (Ubuntu GCC)**:
  ```text
  /usr/bin/x86_64-linux-gnu-ld.bfd: CMakeFiles/postaldecode_tests_shared.dir/tests/unit/test_four_state.cpp.o: in function `run_four_state_tests()':
  test_four_state.cpp:(.text+0x43c): undefined reference to `postaldecode::classification::classify_four_state(std::vector<postaldecode::detection::BarGeometry, std::allocator<postaldecode::detection::BarGeometry> > const&)'
  collect2: error: ld returned 1 exit status
  ```
- **Confirmed Root Cause (verified by `CMakeLists.txt` inspection)**:
  - `CMakeLists.txt` configures the `postaldecode` shared library target with `C_VISIBILITY_PRESET hidden` and `CXX_VISIBILITY_PRESET hidden`.
  - `postaldecode_tests_shared` links against `postaldecode` (shared) while directly calling the internal C++ function `postaldecode::classification::classify_four_state(...)` from `tests/unit/test_four_state.cpp`, which is not exported from the shared library.
- **Files Changed**: `CMakeLists.txt`, `tests/unit/test_main.cpp`.
- **Corrective Action**: Separated internal C++ unit tests (`tests/unit/test_four_state.cpp`) into `postaldecode_tests_static` only, while keeping `postaldecode_tests_shared` focused on public C API tests (`POSTALDECODE_SHARED_TEST_SOURCES`, guarded by `#ifndef POSTALDECODE_SHARED` in `tests/unit/test_main.cpp`). `classify_four_state()` remains internal with `CXX_VISIBILITY_PRESET hidden`.
- **Actual Validation Results**:
  - **Commit**: `e0c427e4855e9660c21ede92659d787372eca24b` (`Fix shared library test target linkage`)
  - **Workflow Run**: `48023964689` (`https://github.com/websitewideworld-cloud/PostalDecode/actions/runs/48023964689`)
  - **Windows (MSVC)**: `PASS` (54s, Job ID `147331798315`) — static & shared Release builds, CTest, and C examples all passed.
  - **Ubuntu (GCC + Sanitizers)**: `PASS` (23s, Job ID `147331797770`) — static & shared Release builds, CTest, C examples, and ASan + UBSan CTest all passed.
- **Resolution Status**: **RESOLVED (Independently Verified on CI)**.
