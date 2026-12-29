cmake_minimum_required(VERSION 3.16)
project(postaldecode_flutter_bridge LANGUAGES C CXX)

include(FetchContent)

set(POSTALDECODE_BUILD_SHARED ON CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_STATIC OFF CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(POSTALDECODE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    postaldecode
    GIT_REPOSITORY https://github.com/websitewideworld-cloud/PostalDecode.git
    GIT_TAG        f42d2ca52f84a7827cdb538b3137154b96fa616e
    GIT_SHALLOW    FALSE
)

FetchContent_MakeAvailable(postaldecode)
