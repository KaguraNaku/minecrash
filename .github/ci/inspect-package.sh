#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

# Inspect the packages without starting the game. The installers for macOS
# and AppImage have already verified and bundled the staged application.
case "$1" in
    deb)
        test "$(dpkg-deb --field dist/*.deb Architecture)" = amd64
        test "$(dpkg-deb --field dist/*.deb Version)" = "$(<packaging/version)-$2"
        dpkg-deb --extract dist/*.deb "$RUNNER_TEMP/native"
        prefix="$RUNNER_TEMP/native/usr"
        ;;
    arch)
        mkdir -p "$RUNNER_TEMP/native"
        bsdtar -xf dist/*.pkg.tar.zst -C "$RUNNER_TEMP/native"
        prefix="$RUNNER_TEMP/native/usr"
        ;;
    appimage)
        prefix=build/AppDir/usr
        readelf -h dist/*.AppImage | grep -F 'X86-64'
        ;;
    windows)
        unzip -q dist/*.zip -d build/portable
        objdump -f build/portable/Minesweeper/minesweeper.exe | grep -F 'pei-x86-64'
        notices=build/portable/Minesweeper/licenses
        ;;
    macos)
        app=build/macos/minesweeper.app/Contents
        lipo "$app/MacOS/minesweeper" -verify_arch arm64
        notices="$app/Resources/licenses"
        ;;
    *)
        echo "Unknown package type: $1" >&2
        exit 2
        ;;
esac

case "$1" in
    deb|arch|appimage)
        binary=minecrash
        if [[ $1 == appimage ]]; then binary=minesweeper; fi
        readelf -h "$prefix/bin/$binary" | grep -F 'X86-64'
        notices="$prefix/share/doc/$binary/licenses"
        ;;
esac

for name in LICENSE minesweeper-notice.txt qt-notice.txt LGPL-3.0-only.txt GCC-exception-3.1.txt; do
    if [[ ! -s "$notices/$name" ]]; then
        echo "Missing or empty license file: $name" >&2
        exit 1
    fi
done
cmp LICENSE "$notices/LICENSE"
