cmake_minimum_required(VERSION 3.16)
project(PostalDecode VERSION 1.0.0 LANGUAGES C CXX)
add_compile_definitions(POSTALDECODE_VERSION="${PROJECT_VERSION}")

option(POSTALDECODE_BUILD_SHARED "Build shared library" ON)
option(POSTALDECODE_BUILD_STATIC "Build static library" ON)
option(POSTALDECODE_BUILD_TESTS "Build test suite" ON)
option(POSTALDECODE_BUILD_EXAMPLES "Build C examples" ON)
option(POSTALDECODE_ENABLE_SANITIZERS "Enable ASan/UBSan on supported compilers" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(POSTALDECODE_SOURCES
    src/api/postaldecode_api.cpp
    src/core/context.cpp
    src/image/grayscale.cpp
    src/detection/locator.cpp
    src/classification/two_state.cpp
    src/classification/four_state.cpp
    src/validation/checksum.cpp
    src/formats/postnet/postnet_decoder.cpp
    src/formats/planet/planet_decoder.cpp
    src/formats/rm4scc/rm4scc_decoder.cpp
    src/formats/kix/kix_decoder.cpp
    src/formats/japan_post/japan_post_decoder.cpp
    src/formats/imb/imb_decoder.cpp
    src/formats/auspost/auspost_decoder.cpp
    src/formats/korea_post/korea_post_decoder.cpp
    src/formats/mailmark/mailmark_decoder.cpp
)

function(postaldecode_configure_target target)
    target_include_directories(${target}
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(POSTALDECODE_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

if(POSTALDECODE_BUILD_SHARED)
    add_library(postaldecode SHARED ${POSTALDECODE_SOURCES})
    target_compile_definitions(postaldecode PRIVATE POSTALDECODE_EXPORTS PUBLIC POSTALDECODE_SHARED)
    set_target_properties(postaldecode PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION 0
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
    postaldecode_configure_target(postaldecode)
endif()

if(POSTALDECODE_BUILD_STATIC)
    add_library(postaldecode_static STATIC ${POSTALDECODE_SOURCES})
    target_compile_definitions(postaldecode_static PUBLIC POSTALDECODE_STATIC)
    set_target_properties(postaldecode_static PROPERTIES POSITION_INDEPENDENT_CODE ON)
    postaldecode_configure_target(postaldecode_static)
endif()

if(POSTALDECODE_BUILD_TESTS)
    enable_testing()
    set(POSTALDECODE_SHARED_TEST_SOURCES
        tests/unit/test_main.cpp
        tests/unit/test_postnet.cpp
        tests/unit/test_planet.cpp
        tests/integration/test_pipeline.cpp
        tests/false_positives/test_false_positives.cpp
    )

    set(POSTALDECODE_TEST_SOURCES
        ${POSTALDECODE_SHARED_TEST_SOURCES}
        tests/unit/test_four_state.cpp
        tests/unit/test_rm4scc.cpp
        tests/unit/test_kix.cpp
        tests/unit/test_japan_post.cpp
        tests/unit/test_imb.cpp
        tests/unit/test_auspost.cpp
        tests/unit/test_korea_post.cpp
        tests/unit/test_mailmark.cpp
    )

    if(TARGET postaldecode_static)
        add_executable(postaldecode_tests_static ${POSTALDECODE_TEST_SOURCES})
        target_link_libraries(postaldecode_tests_static PRIVATE postaldecode_static)
        target_include_directories(postaldecode_tests_static PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        if(MSVC)
            target_compile_options(postaldecode_tests_static PRIVATE /W4)
        else()
            target_compile_options(postaldecode_tests_static PRIVATE -Wall -Wextra -Wpedantic)
            if(POSTALDECODE_ENABLE_SANITIZERS)
                target_compile_options(postaldecode_tests_static PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
                target_link_options(postaldecode_tests_static PRIVATE -fsanitize=address,undefined)
            endif()
        endif()
        add_test(NAME postaldecode_tests_static COMMAND postaldecode_tests_static)
    endif()

    if(TARGET postaldecode)
        add_executable(postaldecode_tests_shared ${POSTALDECODE_SHARED_TEST_SOURCES})
        target_link_libraries(postaldecode_tests_shared PRIVATE postaldecode)
        target_include_directories(postaldecode_tests_shared PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        if(MSVC)
            target_compile_options(postaldecode_tests_shared PRIVATE /W4)
        else()
            target_compile_options(postaldecode_tests_shared PRIVATE -Wall -Wextra -Wpedantic)
            if(POSTALDECODE_ENABLE_SANITIZERS)
                target_compile_options(postaldecode_tests_shared PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
                target_link_options(postaldecode_tests_shared PRIVATE -fsanitize=address,undefined)
            endif()
        endif()
        add_test(NAME postaldecode_tests_shared COMMAND postaldecode_tests_shared)
    endif()
endif()

if(POSTALDECODE_BUILD_EXAMPLES)
    if(TARGET postaldecode_static)
        add_executable(example_decode_gray_static examples/c/decode_gray.c)
        target_link_libraries(example_decode_gray_static PRIVATE postaldecode_static)
        add_executable(example_decode_bars_static examples/c/decode_bars.c)
        target_link_libraries(example_decode_bars_static PRIVATE postaldecode_static)
    endif()
    if(TARGET postaldecode)
        add_executable(example_decode_gray_shared examples/c/decode_gray.c)
        target_link_libraries(example_decode_gray_shared PRIVATE postaldecode)
        add_executable(example_decode_bars_shared examples/c/decode_bars.c)
        target_link_libraries(example_decode_bars_shared PRIVATE postaldecode)
    endif()
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(POSTALDECODE_INSTALL_TARGETS)
if(TARGET postaldecode)
    list(APPEND POSTALDECODE_INSTALL_TARGETS postaldecode)
endif()
if(TARGET postaldecode_static)
    list(APPEND POSTALDECODE_INSTALL_TARGETS postaldecode_static)
endif()

if(POSTALDECODE_INSTALL_TARGETS)
    install(TARGETS ${POSTALDECODE_INSTALL_TARGETS}
        EXPORT PostalDecodeTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT PostalDecodeTargets
        FILE PostalDecodeTargets.cmake
        NAMESPACE PostalDecode::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PostalDecode
    )
    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/PostalDecodeConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/PostalDecodeConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PostalDecode
    )
    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/PostalDecodeConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/PostalDecodeConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/PostalDecodeConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/PostalDecode
    )
endif()
