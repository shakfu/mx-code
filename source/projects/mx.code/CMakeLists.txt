# mx.code: plain text editor, the reference adapter of mxcode_max.

include(${MAX_SDK_BASE}/script/max-pretarget.cmake)
set(CMAKE_OSX_DEPLOYMENT_TARGET "${MXCODE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version" FORCE)

add_library(${PROJECT_NAME} MODULE mx.code.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE mxcode_max)
if (APPLE)
    # Export only the entry point: vendored symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wno-unused-parameter)

include(${MAX_SDK_BASE}/script/max-posttarget.cmake)
