cmake_minimum_required(VERSION 3.16)
project(postaldecode_flutter_bridge LANGUAGES C CXX)

set(POSTALDECODE_BUILD_SHARED ON CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_STATIC OFF CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# Always build directly from the local repository root so Android never links a stale commit.
add_subdirectory(
    "${CMAKE_CURRENT_LIST_DIR}/../../../../../.."
    "${CMAKE_CURRENT_BINARY_DIR}/postaldecode_build"
)
