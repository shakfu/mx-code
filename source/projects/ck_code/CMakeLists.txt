# ck_code: editor for [chuck~] on mxcode.
# Links neither ChucK nor MSP: it emits addcode, replacecode and remove messages.

include(${MAX_SDK_BASE}/script/max-pretarget.cmake)
set(CMAKE_OSX_DEPLOYMENT_TARGET "${MXCODE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version" FORCE)

set(TS_CHUCK_DIR ${MXCODE_SOURCE_DIR}/thirdparty/tree-sitter-chuck/src)
add_library(ck_code_grammar STATIC ${TS_CHUCK_DIR}/parser.c)
target_include_directories(ck_code_grammar PRIVATE ${TS_CHUCK_DIR})
target_compile_options(ck_code_grammar PRIVATE -w)
set_target_properties(ck_code_grammar PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)

# Headless syntax, shared by the external and the tests.
add_library(ck_code_core STATIC ck_syntax.cpp shreds.cpp)
target_include_directories(ck_code_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ck_code_core PUBLIC mxcode_core ck_code_grammar)
set_target_properties(ck_code_core PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
target_compile_options(ck_code_core PRIVATE ${MXCODE_WARNINGS})

add_library(${PROJECT_NAME} MODULE ck_code.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE mxcode_max ck_code_core)
if (APPLE)
    # Export only the entry point: vendored symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
target_compile_options(${PROJECT_NAME} PRIVATE ${MXCODE_MAX_WARNINGS})
include(${MAX_SDK_BASE}/script/max-posttarget.cmake)

# Tests share mxcode's harness (test.h, main.cpp).
set(MXCODE_TESTS_DIR ${MXCODE_SOURCE_DIR}/projects/mxcode/tests)
file(GLOB CK_CODE_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
add_executable(ck_code_tests ${MXCODE_TESTS_DIR}/main.cpp ${CK_CODE_TESTS})
target_include_directories(ck_code_tests PRIVATE ${MXCODE_TESTS_DIR})
target_link_libraries(ck_code_tests PRIVATE ck_code_core)
set_target_properties(ck_code_tests PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
add_test(NAME ck_code_tests COMMAND ck_code_tests)
