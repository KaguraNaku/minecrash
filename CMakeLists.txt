cmake_minimum_required(VERSION 3.25)
project(minesweeper LANGUAGES CXX)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets LinguistTools)

option(MINESWEEPER_USE_QT_PCH "Precompile common Qt headers for the GUI" OFF)
option(MINESWEEPER_USE_CCACHE "Use ccache when available" OFF)

set(CMAKE_AUTOMOC ON)
qt_add_executable(minesweeper WIN32 MACOSX_BUNDLE
    board.cpp
    minesweeper.cpp
    app/main.cpp
    app/custom_board.h
    app/languages.cpp
    app/languages.h
    app/themes.cpp
    app/themes.h
    gui/art.cpp
    gui/minefield.cpp
    gui/minefield.h
    gui/theme.cpp
    gui/theme.h
    gui/window.cpp
    gui/window.h
)
target_include_directories(minesweeper PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(minesweeper PRIVATE Qt6::Widgets)
if(WIN32)
    target_link_libraries(minesweeper PRIVATE bcrypt)
endif()

if(MINESWEEPER_USE_QT_PCH)
    target_precompile_headers(minesweeper PRIVATE
        <QApplication> <QEvent> <QIcon> <QPainter> <QWidget>
    )
    set_source_files_properties(board.cpp minesweeper.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

if(MINESWEEPER_USE_CCACHE AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
    find_program(CCACHE_EXECUTABLE ccache)
    if(CCACHE_EXECUTABLE)
        set_property(TARGET minesweeper PROPERTY CXX_COMPILER_LAUNCHER
            "${CCACHE_EXECUTABLE}" "cache_dir=${CMAKE_CURRENT_BINARY_DIR}/.ccache"
        )
        if(MINESWEEPER_USE_QT_PCH AND NOT CMAKE_DISABLE_PRECOMPILE_HEADERS)
            # Keep ccache's PCH compatibility settings local to this build.
            set_property(TARGET minesweeper APPEND PROPERTY CXX_COMPILER_LAUNCHER
                "sloppiness=pch_defines,time_macros"
            )
            if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
                target_compile_options(minesweeper PRIVATE -Xclang -fno-pch-timestamp)
            endif()
        endif()
    else()
        message(STATUS "ccache not found, compiling without a cache")
    endif()
endif()

qt_add_translations(minesweeper
    TS_FILES
        translations/minesweeper_zh_CN.ts
        translations/minesweeper_zh_TW.ts
        translations/minesweeper_ja.ts
    RESOURCE_PREFIX "/i18n"
    LUPDATE_OPTIONS -locations none -source-language en
    LRELEASE_OPTIONS -nounfinished
)
set_target_properties(minesweeper PROPERTIES
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

include(packaging/install.cmake)
