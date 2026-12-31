cmake_minimum_required(VERSION 3.16)

project(ClassicClouds LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ClassicClouds targets Windows (32-bit x86).")
endif()

# Enforce 32-bit x86 (Win32) since gta_sa.exe is a 32-bit process
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "ClassicClouds must be built as 32-bit (Win32). Reconfigure with: cmake -B build -A Win32")
endif()

add_library(ClassicClouds SHARED src/dllmain.cpp)

set_target_properties(ClassicClouds PROPERTIES
    PREFIX ""
    SUFFIX ".asi"
    OUTPUT_NAME "ClassicClouds"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/dist"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/dist"
)

target_include_directories(ClassicClouds PRIVATE src)

target_compile_definitions(ClassicClouds PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
)

target_link_libraries(ClassicClouds PRIVATE user32)

if(MSVC)
    target_compile_options(ClassicClouds PRIVATE
        /W3
        /EHsc
        $<$<CONFIG:Release>:/O2>
    )
endif()

add_custom_command(TARGET ClassicClouds POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/packaging/ClassicClouds.ini"
        "${CMAKE_BINARY_DIR}/dist/ClassicClouds.ini"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/packaging/ClassicClouds.txd"
        "${CMAKE_BINARY_DIR}/dist/ClassicClouds.txd"
)
