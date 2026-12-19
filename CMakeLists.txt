cmake_minimum_required(VERSION 3.21)
project(QuirewiseVector VERSION 0.9.0 LANGUAGES C)

# Vector provider. The v0.3 SVG/SVGZ/CAD readers are absorbed into src/v03
# under qwvector_*; XML calls route to the absorbed data package and image
# helpers to the absorbed image package.

option(QUIREWISE_BUILD_SHARED "Build Quirewise libraries as shared libraries" OFF)
if(QUIREWISE_BUILD_SHARED)
    set(QW_LIBRARY_TYPE SHARED)
else()
    set(QW_LIBRARY_TYPE STATIC)
endif()

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(NOT TARGET Quirewise::Core)
    if(QUIREWISE_CORE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_CORE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-core")
    else()
        find_package(QuirewiseCore CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Types)
    if(QUIREWISE_TYPES_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_TYPES_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-types")
    else()
        find_package(QuirewiseTypes CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Deflate)
    if(QUIREWISE_DEFLATE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_DEFLATE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-deflate")
    else()
        find_package(QuirewiseDeflate CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Charset)
    if(QUIREWISE_CHARSET_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_CHARSET_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-charset")
    else()
        find_package(QuirewiseCharset CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Data)
    if(QUIREWISE_DATA_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_DATA_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-data")
    else()
        find_package(QuirewiseData CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Image)
    if(QUIREWISE_IMAGE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_IMAGE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-image")
    else()
        find_package(QuirewiseImage CONFIG REQUIRED)
    endif()
endif()

file(GLOB_RECURSE QW_VECTOR_ABSORBED CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/*.c")

add_library(quirewise_vector ${QW_LIBRARY_TYPE}
    src/vector_provider.c
    src/vector_reader.c
    ${QW_VECTOR_ABSORBED})
add_library(Quirewise::Vector ALIAS quirewise_vector)
set_target_properties(quirewise_vector PROPERTIES
    EXPORT_NAME Vector
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON)
target_compile_features(quirewise_vector PUBLIC c_std_11)
target_include_directories(quirewise_vector
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/formats/cad"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/formats/svg")
target_link_libraries(quirewise_vector
    PUBLIC Quirewise::Core
    PRIVATE Quirewise::Types Quirewise::Deflate Quirewise::Charset Quirewise::Data Quirewise::Image)
if(UNIX)
    target_link_libraries(quirewise_vector PRIVATE m)
endif()

if(MSVC)
    target_compile_options(quirewise_vector PRIVATE /W4)
else()
    target_compile_options(quirewise_vector PRIVATE -Wall -Wextra -Wpedantic
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes)
endif()


install(TARGETS quirewise_vector EXPORT QuirewiseVectorTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES include/quirewise/vector/vector.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/quirewise/vector")
install(EXPORT QuirewiseVectorTargets
    FILE QuirewiseVectorTargets.cmake
    NAMESPACE Quirewise::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseVector")
configure_package_config_file(
    cmake/QuirewiseVectorConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseVectorConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseVector")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseVectorConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseVectorConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseVectorConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseVector")

if(QUIREWISE_BUILD_SHARED AND WIN32)
    set_target_properties(quirewise_vector PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

if(BUILD_TESTING)
    function(qw_vector_test name source)
        add_executable(${name} ${source})
        target_compile_features(${name} PRIVATE c_std_11)
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/core"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/formats/cad"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/vector/src/formats/svg")
        target_link_libraries(${name} PRIVATE Quirewise::Vector)
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    add_executable(quirewise_vector_test tests/vector_test.c)
    target_compile_features(quirewise_vector_test PRIVATE c_std_11)
    target_compile_definitions(quirewise_vector_test PRIVATE
        QW_VECTOR_SVG_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sample.svg"
        QW_VECTOR_SVGZ_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sample.svgz"
        QW_VECTOR_DXF_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sample.dxf")
    target_link_libraries(quirewise_vector_test PRIVATE Quirewise::Vector)
    add_test(NAME quirewise_vector COMMAND quirewise_vector_test)

    qw_vector_test(quirewise_vector_cad_test tests/cad_dxf_test.c)
    target_compile_definitions(quirewise_vector_cad_test PRIVATE
        QW_CAD_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
    qw_vector_test(quirewise_vector_fuzz_smoke tests/vector_fuzz_smoke.c)
endif()

