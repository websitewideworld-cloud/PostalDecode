# Third-Party Notices and Dependency Inventory

PostalDecode's runtime library has **zero third-party runtime dependencies**.
It depends only on the C++17 standard library and a C99/C++ compatible compiler.

## Test and Development Dependencies (Not Linked Into Runtime Library)

No third-party libraries are bundled in this repository.
If optional external test tools (such as GoogleTest or libzint for reference vector generation) are used in external CI or local test harnesses, they must comply with the project licensing policy (BSD/MIT/Apache-2.0 only; no GPL/LGPL/AGPL).
