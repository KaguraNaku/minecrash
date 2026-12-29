cmake_minimum_required(VERSION 3.25)
project(minesweeper LANGUAGES CXX)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets LinguistTools)

option(MINESWEEPER_USE_QT_PCH "Precompile common Qt headers for the GUI" OFF)
option(MINESWEEPER_USE_CCACHE "Use ccache when available" OFF)

option(MINECRASH_BUILD_AUDIO "Build the optional music plugin and Solfège theme" OFF)
option(MINECRASH_BUILD_CHRISTMAS "Include the optional Christmas theme pack" OFF)

include(GNUInstallDirs)
set(CMAKE_INSTALL_DEFAULT_COMPONENT_NAME Base)
if(WIN32 OR APPLE)
    set(MINECRASH_PORTABLE_EXT ON)
else()
    option(MINECRASH_PORTABLE_EXT "Install EXT next to a portable executable or AppImage" OFF)
endif()
if(MINECRASH_PORTABLE_EXT)
    set(ext_plugin_dir "minecrash-ext/plugins")
    set(ext_data_dir "minecrash-ext")
else()
    set(ext_plugin_dir "${CMAKE_INSTALL_LIBDIR}/minecrash")
    set(ext_data_dir "${CMAKE_INSTALL_DATADIR}/minecrash")
endif()

add_subdirectory(src/backend)

set(CMAKE_AUTOMOC ON)
qt_add_executable(minesweeper WIN32 MACOSX_BUNDLE
    src/app/main.cpp
    src/app/appearance.cpp
    src/app/appearance.h
    src/app/custom_board.h
    src/app/languages.cpp
    src/app/languages.h
    src/app/music.cpp
    src/app/music.h
    src/app/music_engine.h
    src/app/theme_file.cpp
    src/app/theme_file.h
    src/app/themes.cpp
    src/app/themes.h
    src/gui/art.cpp
    src/gui/art.h
    src/gui/minefield.cpp
    src/gui/minefield.h
    src/gui/theme.cpp
    src/gui/theme.h
    src/gui/window.cpp
    src/gui/window.h
)
target_include_directories(minesweeper PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(minesweeper PRIVATE minecrash_backend Qt6::Widgets)

if(MINESWEEPER_USE_QT_PCH)
    target_precompile_headers(minesweeper PRIVATE
        <QApplication> <QEvent> <QIcon> <QPainter> <QWidget>
    )
endif()

if(MINESWEEPER_USE_CCACHE AND NOT CMAKE_CXX_COMPILER_LAUNCHER)
    find_program(CCACHE_EXECUTABLE ccache)
    if(CCACHE_EXECUTABLE)
        set_property(TARGET minesweeper minecrash_backend PROPERTY CXX_COMPILER_LAUNCHER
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

# Even a minimal installation can load the optional plugin later.
target_compile_definitions(minesweeper PRIVATE
    MINECRASH_AUDIO_FILE="minecrash_audio${CMAKE_SHARED_LIBRARY_SUFFIX}"
)
if(UNIX AND NOT MINECRASH_PORTABLE_EXT)
    file(RELATIVE_PATH plugin_dir "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_LIBDIR}/minecrash")
    file(RELATIVE_PATH data_dir "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_DATADIR}/minecrash")
    target_compile_definitions(minesweeper PRIVATE
        MINECRASH_PLUGIN_DIR="${plugin_dir}"
        MINECRASH_DATA_DIR="${data_dir}"
    )
endif()

if(MINECRASH_BUILD_AUDIO OR MINECRASH_BUILD_CHRISTMAS)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ext/CMakeLists.txt")
        message(FATAL_ERROR
            "Minecrash EXT is missing. Run 'git submodule update --init -- ext' "
            "from the repository root, or disable MINECRASH_BUILD_AUDIO and MINECRASH_BUILD_CHRISTMAS.")
    endif()
    add_subdirectory(ext)
    if(TARGET minecrash_audio)
        target_include_directories(minecrash_audio PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    endif()
endif()
include(packaging/install.cmake)
