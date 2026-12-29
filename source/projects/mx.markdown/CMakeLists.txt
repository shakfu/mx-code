# mx.markdown: a comment that holds Markdown, rendered as HTML.
#   md4c       Markdown -> HTML
#   litehtml   HTML and CSS -> drawing calls (html_view.h)
#   SheenBidi  order of right-to-left text (bidi.h)
# Vendored, warnings off; see source/thirdparty/litehtml/VENDOR.md.
set(MD4C_DIR ${MXCODE_SOURCE_DIR}/thirdparty/md4c/src)
set(LITEHTML_DIR ${MXCODE_SOURCE_DIR}/thirdparty/litehtml)
set(SHEENBIDI_DIR ${MXCODE_SOURCE_DIR}/thirdparty/sheenbidi)
file(GLOB TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
mxcode_add_external(
    SOURCES mx.markdown.cpp
    CORE_SOURCES markdown.cpp markdown_pairs.cpp markdown_syntax.cpp html_view.cpp bidi.cpp
    TESTS ${TESTS})

add_library(mxcode_md4c STATIC ${MD4C_DIR}/md4c.c ${MD4C_DIR}/md4c-html.c ${MD4C_DIR}/entity.c)
target_include_directories(mxcode_md4c PUBLIC ${MD4C_DIR})
target_compile_definitions(mxcode_md4c PRIVATE MD4C_USE_UTF8)

file(GLOB LITEHTML_SOURCES CONFIGURE_DEPENDS ${LITEHTML_DIR}/src/*.cpp ${LITEHTML_DIR}/src/gumbo/*.c)
add_library(mxcode_litehtml STATIC ${LITEHTML_SOURCES})
target_include_directories(mxcode_litehtml
    PUBLIC ${LITEHTML_DIR}/include
    PRIVATE ${LITEHTML_DIR}/include/litehtml ${LITEHTML_DIR}/src/gumbo/include ${LITEHTML_DIR}/src/gumbo/include/gumbo)
if (MSVC)
    target_include_directories(mxcode_litehtml PRIVATE ${LITEHTML_DIR}/src/gumbo/visualc/include)
    target_compile_options(mxcode_litehtml PRIVATE /permissive- /utf-8) # as upstream
endif ()

add_library(mxcode_sheenbidi STATIC ${SHEENBIDI_DIR}/Source/SheenBidi.c)
target_include_directories(mxcode_sheenbidi PUBLIC ${SHEENBIDI_DIR}/Headers PRIVATE ${SHEENBIDI_DIR}/Source)
target_compile_definitions(mxcode_sheenbidi PRIVATE SB_CONFIG_UNITY)

foreach (lib mxcode_md4c mxcode_litehtml mxcode_sheenbidi)
    target_compile_options(${lib} PRIVATE -w)
    set_target_properties(${lib} PROPERTIES
        C_STANDARD 99 CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
endforeach ()
target_link_libraries(mx.markdown_core PRIVATE mxcode_md4c mxcode_litehtml mxcode_sheenbidi)
