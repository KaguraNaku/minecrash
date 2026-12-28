include(GNUInstallDirs)

set(runtime_dir "${CMAKE_INSTALL_BINDIR}")
if(WIN32)
    set(runtime_dir ".")
    set(notice_dir "licenses")
elseif(APPLE)
    set(notice_dir "minesweeper.app/Contents/Resources/licenses")
else()
    set(notice_dir "${CMAKE_INSTALL_DATADIR}/doc/minesweeper/licenses")
endif()

install(TARGETS minesweeper
    BUNDLE DESTINATION .
    RUNTIME DESTINATION "${runtime_dir}"
)
configure_file("${CMAKE_CURRENT_LIST_DIR}/qt-notice.in" qt-notice.txt @ONLY)
install(FILES
    "${PROJECT_SOURCE_DIR}/LICENSE"
    "${CMAKE_CURRENT_LIST_DIR}/minesweeper-notice.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/qt-notice.txt"
    "${CMAKE_CURRENT_LIST_DIR}/licenses/LGPL-3.0-only.txt"
    DESTINATION "${notice_dir}"
)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/licenses/GCC-exception-3.1.txt"
        DESTINATION "${notice_dir}")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/minesweeper.desktop"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/minesweeper.svg"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")

    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME "minesweeper")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Desktop Minesweeper game built with Qt 6 Widgets")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/KaguraNaku/minesweeper")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "KaguraNaku <97681505+KaguraNaku@users.noreply.github.com>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-translations-l10n")
    include(CPack)
endif()
