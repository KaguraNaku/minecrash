cmake_minimum_required(VERSION 3.25)
project(minesweeper LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)
qt_add_executable(minesweeper WIN32 MACOSX_BUNDLE
    board.cpp
    minesweeper.cpp
    app/main.cpp
    app/custom_board.h
    gui/art.cpp
    gui/minefield.cpp
    gui/minefield.h
    gui/window.cpp
    gui/window.h
)
target_include_directories(minesweeper PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(minesweeper PRIVATE Qt6::Widgets)
set_target_properties(minesweeper PROPERTIES
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
