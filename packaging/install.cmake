set(game_binary "minesweeper")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    option(MINECRASH_NATIVE_PACKAGE "Use the Minecrash name for distro packages" OFF)
    if(MINECRASH_NATIVE_PACKAGE)
        # The AUR's unrelated minesweeper package owns /usr/bin/minesweeper.
        set(game_binary "minecrash")
        set_target_properties(minesweeper PROPERTIES OUTPUT_NAME "${game_binary}")
    endif()
endif()

set(runtime_dir "${CMAKE_INSTALL_BINDIR}")
if(WIN32)
    set(runtime_dir ".")
    set(notice_dir "licenses")
elseif(APPLE)
    set(notice_dir "minesweeper.app/Contents/Resources/licenses")
else()
    set(notice_dir "${CMAKE_INSTALL_DATADIR}/doc/${game_binary}/licenses")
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

if(MINECRASH_BUILD_AUDIO)
    if(MINECRASH_PORTABLE_EXT)
        set(ext_notice_dir "minecrash-ext/licenses")
    else()
        set(ext_notice_dir "${CMAKE_INSTALL_DATADIR}/doc/${game_binary}-ext/licenses")
    endif()
    configure_file("${CMAKE_CURRENT_LIST_DIR}/qt-ext-notice.in" qt-ext-notice.txt @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qt-ext-notice.txt"
        DESTINATION "${ext_notice_dir}" COMPONENT Ext)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    configure_file("${CMAKE_CURRENT_LIST_DIR}/minesweeper.desktop.in"
        "${game_binary}.desktop" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${game_binary}.desktop"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES "${CMAKE_CURRENT_LIST_DIR}/minesweeper.svg"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
        RENAME "${game_binary}.svg")

    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME "${game_binary}")
    file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/version" CPACK_PACKAGE_VERSION LIMIT_COUNT 1)
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Desktop Minesweeper game built with Qt 6 Widgets")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/KaguraNaku/minecrash")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "KaguraNaku <97681505+KaguraNaku@users.noreply.github.com>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "games")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    if(MINECRASH_BUILD_AUDIO OR MINECRASH_BUILD_CHRISTMAS)
        set(CPACK_DEB_COMPONENT_INSTALL ON)
        set(CPACK_COMPONENTS_ALL Base Ext)
        set(CPACK_COMPONENTS_GROUPING IGNORE)
        set(CPACK_DEBIAN_BASE_PACKAGE_NAME "${game_binary}")
        set(CPACK_DEBIAN_BASE_PACKAGE_DEPENDS "qt6-qpa-plugins")
        set(CPACK_DEBIAN_BASE_PACKAGE_RECOMMENDS "qt6-translations-l10n")
        set(CPACK_DEBIAN_EXT_PACKAGE_NAME "${game_binary}-ext")
        set(CPACK_DEBIAN_EXT_DESCRIPTION "Optional music and visual themes for Minecrash")
        # CPack includes the distro revision when generating this exact dependency.
        set(CPACK_DEBIAN_ENABLE_COMPONENT_DEPENDS ON)
        set(CPACK_COMPONENT_EXT_DEPENDS Base)
    else()
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
        set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-translations-l10n")
    endif()
    include(CPack)
endif()
