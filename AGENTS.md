# AGENTS.md — PostalDecode Permanent Engineering Rules

This file defines the mandatory engineering workflow for all coding agents working on `websitewideworld-cloud/PostalDecode` (`C:\barcode_Scan`).

## 1. Core Engineering Principle

Every task must follow:

`INSPECT → UNDERSTAND → PLAN → IMPLEMENT → BUILD → TEST → FIX → REGRESSION TEST → VERIFY GITHUB ACTIONS → DOCUMENT → REPORT`

Code that has not passed its required verification must never be presented as completed work.

## 2. Mandatory Pre-Task Inspection

Before modifying any code:
1. Read `AGENTS.md`, `docs/PROJECT_STATUS.md`, `docs/CI_HISTORY.md`, `docs/ROADMAP.md`, `docs/ARCHITECTURE.md`, and `docs/TESTING.md`.
2. Inspect local Git state:
   ```powershell
   git status --short
   git branch --show-current
   git log -5 --oneline
   ```
3. Inspect GitHub Actions directly using the authenticated GitHub CLI (`gh`):
   ```powershell
   gh run list --repo websitewideworld-cloud/PostalDecode --limit 15
   gh run view <RUN_ID> --repo websitewideworld-cloud/PostalDecode
   gh run view <RUN_ID> --repo websitewideworld-cloud/PostalDecode --log-failed
   ```
   - Identify the latest run for the current branch and commit, any failed/cancelled/pending workflows, and any unresolved failures from previous commits.
   - Do not ignore failures from older commits; determine whether they remain relevant.
   - If `gh run view --log-failed` fails, inspect job IDs via `--json jobs`, inspect individual jobs, or check the GitHub Actions web URL. Never invent missing log contents.

## 3. Mandatory Self-Verification After Every Change

1. **Plan**: Identify files to change, existing behavior to preserve, relevant tests, regression risks, public API/ABI impact, and required build configurations.
2. **Implement**: Make the smallest appropriate change. Do not weaken or disable tests. Do not introduce unrelated refactoring.
3. **Build**: Build all available configurations (Static, Shared, Debug, Release, Windows MSVC, and Ubuntu GCC via CI).
4. **Test**: Run all unit tests, integration tests, format regression tests, C API tests, C examples, static/shared test executables, and sanitizers where supported. When shared infrastructure changes, test every existing decoder affected by it.
5. **Fix Failures**: If any required build or test fails, stop feature development, capture the actual error, identify the root cause, apply the smallest safe correction, and rerun failed + regression tests until passing or genuinely blocked.
6. **Verify CI**: After an authorized push, inspect the exact pushed commit's GitHub Actions run (`gh run list --commit <SHA>`, `gh run watch <RUN_ID> --exit-status`, `gh run view <RUN_ID> --log-failed`). Never confuse an older commit's pass with the current commit's status.
7. **Document**: Update `docs/PROJECT_STATUS.md`, `docs/CI_HISTORY.md` (when applicable), `docs/TESTING.md` (when procedures change), and `docs/ARCHITECTURE.md` (only when architecture genuinely changes).

## 4. Verification Status Definitions

Every report must use these exact meanings:
- `PASS`: The check was actually executed and succeeded.
- `FAIL`: The check was executed and failed.
- `NOT RUN`: The check was not executed.
- `BLOCKED`: The check could not execute because of an identified blocker.
- `PENDING`: The relevant external workflow is still running.

Never report an unexecuted test as `PASS`, and never report an agent's claimed result as independently verified without inspecting the actual evidence.

## 5. Protect Existing Functionality & ABI

- Preserve the stable C99-compatible public API/ABI (`include/postaldecode/`).
- Preserve C++17 internal implementation, explicit memory ownership, and exception containment at the C ABI.
- Preserve 100% offline operation and zero third-party runtime dependencies.
- Preserve existing POSTNET and PLANET behavior.
- Do not introduce Flutter, Android/iOS SDKs, ZXing, ML Kit, cloud APIs, or UI dependencies.
- Do not perform unrelated refactoring or delete existing tests to make CI green.

## 6. Git & Approval Gates

- **Do not commit** without explicit user approval.
- **Do not push** without explicit user approval.
- **Do not merge** without explicit user approval.
- **Do not change** branch protection, repository settings, Git config, or credentials without explicit approval.
- **Do not start** any new roadmap phase (Phase 2B, 2C, 2D, 3, 4, 5) without explicit approval.
- When a failure is found, prepare the correction and report it; stop before committing or pushing unless authorized.
