#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

# Inspect the Base executable and its optional EXT plugin without starting either.
if [[ $1 == deb ]]; then
    for file in dist/minecrash_*.deb dist/minecrash-ext_*.deb; do
        test "$(dpkg-deb --field "$file" Architecture)" = amd64
        test "$(dpkg-deb --field "$file" Version)" = "$(<packaging/version)-$2"
    done
    dpkg-deb --extract dist/minecrash_*.deb "$RUNNER_TEMP/base"
    dpkg-deb --extract dist/minecrash-ext_*.deb "$RUNNER_TEMP/ext"
fi

case "$1" in
    deb|arch)
        # The Arch workflow has already unpacked both packages here.
        prefix="$RUNNER_TEMP/base/usr"
        extra="$RUNNER_TEMP/ext/usr"
        plugin=$(find "$extra" -name minecrash_audio.so -print -quit)
        readelf -h "$prefix/bin/minecrash" | grep -F 'X86-64'
        readelf -h "$plugin" | grep -F 'X86-64'
        notices="$prefix/share/doc/minecrash/licenses"
        ext_notices="$extra/share/doc/minecrash-ext/licenses"
        ;;
    appimage)
        prefix="$2/AppDir/usr"
        ext="$2/extra/minecrash-ext"
        readelf -h dist/*.AppImage | grep -F 'X86-64'
        readelf -h "$prefix/bin/minesweeper" | grep -F 'X86-64'
        readelf -h "$ext/plugins/minecrash_audio.so" | grep -F 'X86-64'
        notices="$prefix/share/doc/minesweeper/licenses"
        ext_notices="$ext/licenses"
        ;;
    windows)
        stage=$(mktemp -d "$PWD/build/inspect.XXXXXXXX")
        unzip -q dist/minecrash-windows-*.zip -d "$stage/base"
        unzip -q dist/minecrash-ext-windows-*.zip -d "$stage/ext"
        base="$stage/base/Minesweeper"
        ext="$stage/ext/Minesweeper/minecrash-ext"
        objdump -f "$base/minesweeper.exe" | grep -F 'pei-x86-64'
        objdump -f "$ext/plugins/minecrash_audio.dll" | grep -F 'pei-x86-64'
        notices="$base/licenses"
        ext_notices="$ext/licenses"
        ;;
    macos)
        app="$2/base/minesweeper.app/Contents"
        ext="$2/extra/minecrash-ext"
        lipo "$app/MacOS/minesweeper" -verify_arch arm64
        lipo "$ext/plugins/minecrash_audio.dylib" -verify_arch arm64
        notices="$app/Resources/licenses"
        ext_notices="$ext/licenses"
        ;;
    *)
        echo "Unknown package type: $1" >&2
        exit 2
        ;;
esac

for name in LICENSE minesweeper-notice.txt qt-notice.txt LGPL-3.0-only.txt GCC-exception-3.1.txt; do
    if [[ ! -s "$notices/$name" ]]; then
        echo "Missing or empty license file: $name" >&2
        exit 1
    fi
done
cmp LICENSE "$notices/LICENSE"
if [[ ! -s "$ext_notices/qt-ext-notice.txt" ]]; then
    echo 'Missing or empty EXT notice' >&2
    exit 1
fi
