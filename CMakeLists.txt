cmake_minimum_required(VERSION 3.19)
project(mx-code C CXX)

if (APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES ${CMAKE_SYSTEM_PROCESSOR} CACHE STRING "macOS architecture" FORCE)
endif ()
# std::filesystem needs 10.15; Xcode 26+ SDKs reject targets below 12.0.
# max-pretarget.cmake forces 10.11, so each external sets this again after it.
set(MXCODE_OSX_DEPLOYMENT_TARGET "12.0")
set(CMAKE_OSX_DEPLOYMENT_TARGET "${MXCODE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version" FORCE)

# max-pretarget.cmake builds externals with /MT; the static libs must match.
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif ()

# Warning flags for project code. MXCODE_MAX_WARNINGS also silences the
# `(method)` casts of class_addmethod, which only Clang reports.
if (MSVC)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS) # C4996 on getenv
    set(MXCODE_WARNINGS /W3)
    set(MXCODE_MAX_WARNINGS /W3)
else ()
    set(MXCODE_WARNINGS -Wall -Wextra -Wno-unused-parameter)
    set(MXCODE_MAX_WARNINGS ${MXCODE_WARNINGS})
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        list(APPEND MXCODE_MAX_WARNINGS -Wno-cast-function-type-mismatch)
    endif ()
endif ()

enable_testing()

set(MXCODE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/source)
set(MAX_SDK_BASE ${MXCODE_SOURCE_DIR}/max-sdk-base)

# tree-sitter runtime (vendored C, warnings off), shared by every project.
set(TS_DIR ${MXCODE_SOURCE_DIR}/thirdparty/tree-sitter/lib)
add_library(mxcode_treesitter STATIC ${TS_DIR}/src/lib.c)
target_include_directories(mxcode_treesitter PUBLIC ${TS_DIR}/include PRIVATE ${TS_DIR}/src)
target_compile_options(mxcode_treesitter PRIVATE -w)
set_target_properties(mxcode_treesitter PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)

# The library first: externals link to it.
add_subdirectory(${MXCODE_SOURCE_DIR}/projects/mxcode)

# One external per other folder of source/projects that has a CMakeLists.txt.
file(GLOB PROJECT_DIRS LIST_DIRECTORIES true ${MXCODE_SOURCE_DIR}/projects/*)
list(REMOVE_ITEM PROJECT_DIRS ${MXCODE_SOURCE_DIR}/projects/mxcode)
foreach (project_dir ${PROJECT_DIRS})
    if (EXISTS ${project_dir}/CMakeLists.txt)
        message(STATUS "Generating: ${project_dir}")
        add_subdirectory(${project_dir})
    endif ()
endforeach ()
