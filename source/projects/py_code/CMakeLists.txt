# py_code: Python editor for [py] on mxcode, tree-sitter highlighting, LSP client.
# Links neither Python nor MSP: it emits `exec`/`eval` messages.

include(${MAX_SDK_BASE}/script/max-pretarget.cmake)
set(CMAKE_OSX_DEPLOYMENT_TARGET "${MXCODE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version" FORCE)

set(TS_PY_DIR ${MXCODE_SOURCE_DIR}/thirdparty/tree-sitter-python/src)
add_library(py_code_grammar STATIC ${TS_PY_DIR}/parser.c ${TS_PY_DIR}/scanner.c)
target_include_directories(py_code_grammar PRIVATE ${TS_PY_DIR})
target_compile_options(py_code_grammar PRIVATE -w)
set_target_properties(py_code_grammar PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)

# Headless: syntax, LSP client, Python environment lookup. Shared by the external and the tests.
file(GLOB PY_CODE_CORE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lsp/*.cpp)
add_library(py_code_core STATIC py_syntax.cpp ${PY_CODE_CORE_SOURCES})
target_include_directories(py_code_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${MXCODE_SOURCE_DIR}/thirdparty/nlohmann/include)
target_link_libraries(py_code_core PUBLIC mxcode_core py_code_grammar)
set_target_properties(py_code_core PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
target_compile_options(py_code_core PRIVATE -Wall -Wextra -Wno-unused-parameter)

add_library(${PROJECT_NAME} MODULE py_code.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE mxcode_max py_code_core)
if (APPLE)
    # Export only the entry point: vendored symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
# The `(method)` casts of class_addmethod trip -Wcast-function-type-mismatch.
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type-mismatch)
include(${MAX_SDK_BASE}/script/max-posttarget.cmake)

# Tests share mxcode's harness (test.h, main.cpp).
set(MXCODE_TESTS_DIR ${MXCODE_SOURCE_DIR}/projects/mxcode/tests)
file(GLOB PY_CODE_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
add_executable(py_code_tests ${MXCODE_TESTS_DIR}/main.cpp ${PY_CODE_TESTS})
target_include_directories(py_code_tests PRIVATE ${MXCODE_TESTS_DIR})
target_link_libraries(py_code_tests PRIVATE py_code_core)
set_target_properties(py_code_tests PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(py_code_tests PRIVATE PY_CODE_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_test(NAME py_code_tests COMMAND py_code_tests)
