cmake_minimum_required(VERSION 3.21)
project(dc-mdview VERSION 1.0.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Svg PrintSupport)
find_package(KF6SyntaxHighlighting REQUIRED)
find_package(md4c CONFIG REQUIRED)

# md4c ships no package version file, so probe the header instead of comparing
# versions. MD_SPAN_A_DETAIL::is_autolink (md4c >= 0.5.0) is the oldest API the
# renderer cannot do without.
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_LIBRARIES md4c::md4c)
check_cxx_source_compiles("
#include <md4c.h>
int main() { MD_SPAN_A_DETAIL d{}; return d.is_autolink; }
" MDVIEW_MD4C_AT_LEAST_0_5)
check_cxx_source_compiles("
#include <md4c.h>
int main() { return (MD_FLAG_FOOTNOTES | MD_FLAG_ADMONITIONS | MD_FLAG_HIGHLIGHT) ? 0 : 1; }
" MDVIEW_MD4C_AT_LEAST_0_6)
unset(CMAKE_REQUIRED_LIBRARIES)
if(NOT MDVIEW_MD4C_AT_LEAST_0_5)
    message(FATAL_ERROR
        "dc-mdview needs md4c 0.5.0 or newer, but the md4c found in ${md4c_DIR} is older "
        "(Debian 12 and Ubuntu 24.04 ship 0.4.8). Install a newer md4c and point CMake at it "
        "with -Dmd4c_DIR=<prefix>/lib/cmake/md4c.")
elseif(MDVIEW_MD4C_AT_LEAST_0_6)
    message(STATUS "md4c >= 0.6: GitHub alerts, footnotes and the inline extensions are enabled")
else()
    message(STATUS "md4c 0.5.x: building without GitHub alerts, footnotes, ==mark==, ^sup^/~sub~, ++ins++, ||spoiler||")
endif()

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
