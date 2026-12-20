# joy_code: editor for [joy], [joy~] and [dsp_graph~] on mxcode, two dialects.
# Links neither Joy nor MSP: it emits `code` messages.

include(${MAX_SDK_BASE}/script/max-pretarget.cmake)
set(CMAKE_OSX_DEPLOYMENT_TARGET "${MXCODE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version" FORCE)

set(TS_JOY_DIR ${MXCODE_SOURCE_DIR}/thirdparty/tree-sitter-joy/src)
set(TS_DSP_DIR ${MXCODE_SOURCE_DIR}/thirdparty/tree-sitter-joydsp/src)
add_library(joy_code_grammar STATIC ${TS_JOY_DIR}/parser.c ${TS_JOY_DIR}/scanner.c ${TS_DSP_DIR}/parser.c)
target_include_directories(joy_code_grammar PRIVATE ${TS_JOY_DIR})
target_compile_options(joy_code_grammar PRIVATE -w)
set_target_properties(joy_code_grammar PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)

# Headless syntax, shared by the external and the tests.
add_library(joy_code_core STATIC joy_syntax.cpp)
target_include_directories(joy_code_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(joy_code_core PUBLIC mxcode_core joy_code_grammar)
set_target_properties(joy_code_core PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
target_compile_options(joy_code_core PRIVATE ${MXCODE_WARNINGS})

add_library(${PROJECT_NAME} MODULE joy_code.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE mxcode_max joy_code_core)
if (APPLE)
    # Export only the entry point: vendored symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
target_compile_options(${PROJECT_NAME} PRIVATE ${MXCODE_MAX_WARNINGS})
include(${MAX_SDK_BASE}/script/max-posttarget.cmake)

# Tests share mxcode's harness (test.h, main.cpp).
set(MXCODE_TESTS_DIR ${MXCODE_SOURCE_DIR}/projects/mxcode/tests)
file(GLOB JOY_CODE_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
add_executable(joy_code_tests ${MXCODE_TESTS_DIR}/main.cpp ${JOY_CODE_TESTS})
target_include_directories(joy_code_tests PRIVATE ${MXCODE_TESTS_DIR})
target_link_libraries(joy_code_tests PRIVATE joy_code_core)
set_target_properties(joy_code_tests PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(joy_code_tests PRIVATE JOY_CODE_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/examples")
add_test(NAME joy_code_tests COMMAND joy_code_tests)
