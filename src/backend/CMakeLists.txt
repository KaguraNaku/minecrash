add_library(minecrash_backend STATIC
    core/board.cpp
    core/board.h
    core/minesweeper.cpp
    core/minesweeper.h
    containers/super_boolvector.h
)
target_include_directories(minecrash_backend PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/containers"
)
set_target_properties(minecrash_backend PROPERTIES
    AUTOMOC OFF
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(WIN32)
    target_link_libraries(minecrash_backend PRIVATE bcrypt)
endif()
