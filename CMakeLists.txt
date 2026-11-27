cmake_minimum_required(VERSION 3.21)
project(dc-mdview VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Svg PrintSupport)
find_package(KF6SyntaxHighlighting REQUIRED)
find_package(md4c CONFIG REQUIRED)

add_library(mdview MODULE
    src/wlxplugin.h
    src/wlx_entry.cpp
    src/Settings.h
    src/Settings.cpp
    src/CodeHighlighter.h
    src/CodeHighlighter.cpp
    src/MarkdownRenderer.h
    src/MarkdownRenderer.cpp
    src/MathRenderer.h
    src/MathRenderer.cpp
    src/MdTextBrowser.h
    src/MdTextBrowser.cpp
    src/MdViewerWidget.h
    src/MdViewerWidget.cpp
)

set_target_properties(mdview PROPERTIES
    PREFIX ""
    OUTPUT_NAME "mdview"
    SUFFIX ".wlx"
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

target_compile_options(mdview PRIVATE -Wall -Wextra -Wpedantic)
target_link_options(mdview PRIVATE "-Wl,-z,nodelete")

target_link_libraries(mdview PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Svg
    Qt6::PrintSupport
    KF6::SyntaxHighlighting
    md4c::md4c
)

option(BUILD_TEST_HOST "Build standalone WLX test host" ON)
if(BUILD_TEST_HOST)
    add_executable(mdview_test tools/mdview_test.cpp)
    target_include_directories(mdview_test PRIVATE src)
    target_compile_options(mdview_test PRIVATE -Wall -Wextra)
    target_link_libraries(mdview_test PRIVATE Qt6::Widgets ${CMAKE_DL_LIBS})
endif()

install(TARGETS mdview
    LIBRARY DESTINATION "$ENV{HOME}/.local/lib/doublecmd/wlx"
)
