#!/usr/bin/env bash
set -euo pipefail

tools="$PWD/build/appimage-tools"
work=${1:-$(mktemp -d "$PWD/build/appimage.XXXXXXXX")}
appdir="$work/AppDir"
ext="$work/extra/minecrash-ext"
output="$PWD/dist/minecrash-linux-x86_64.AppImage"
mkdir -p "$tools" "$PWD/dist"
DESTDIR="$appdir" cmake --install build/packages --component Base --prefix /usr --strip
cmake --install build/packages --component Ext --prefix "$work/extra" --strip

# Pin both the release asset and its contents, including the embedded runtime.
fetch_asset() {
    local repo=$1 asset=$2 file=$3 checksum=$4
    local headers=(--header 'Accept: application/octet-stream')
    if [[ -n "${GH_TOKEN:-}" ]]; then
        headers+=(--header "Authorization: Bearer $GH_TOKEN")
    fi
    printf 'Downloading %s from %s\n' "$file" "$repo"
    curl --fail --silent --show-error --location --retry 3 \
        "${headers[@]}" \
        "https://api.github.com/repos/$repo/releases/assets/$asset" -o "$tools/$file"
    printf '%s  %s\n' "$checksum" "$tools/$file" | sha256sum --check -
    chmod +x "$tools/$file"
}
fetch_asset linuxdeploy/linuxdeploy 817816807 linuxdeploy-x86_64.AppImage \
    36afdc02a991409fc418c110ecc23b1d0e89b792b437551d64a165c585efb0a1
fetch_asset linuxdeploy/linuxdeploy-plugin-qt 525032210 linuxdeploy-plugin-qt-x86_64.AppImage \
    cfc1055b2b9dbc08412b579f20990b7b41a17b61beaa5847dc9477c96c9e9617
fetch_asset AppImage/appimagetool 715388534 appimagetool-x86_64.AppImage \
    e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03
fetch_asset AppImage/type2-runtime 657374641 runtime-x86_64 \
    617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46
unset GH_TOKEN

export APPIMAGE_EXTRACT_AND_RUN=1 ARCH=x86_64
export PATH="$tools:$PATH"
QMAKE=$(command -v qmake6)
export QMAKE
platforms=$("$QMAKE" -query QT_INSTALL_PLUGINS)/platforms
for plugin in "$platforms"/libqwayland*.so; do
    if [[ -f "$plugin" ]]; then
        export EXTRA_PLATFORM_PLUGINS="${EXTRA_PLATFORM_PLUGINS:+$EXTRA_PLATFORM_PLUGINS;}${plugin##*/}"
    fi
done
linuxdeploy-x86_64.AppImage --appdir "$appdir" --plugin qt
test -x "$appdir/AppRun"
test -f "$appdir/usr/plugins/platforms/libqxcb.so"
test ! -e "$appdir/usr/lib/libQt6Multimedia.so.6"
test ! -e "$appdir/usr/share/minecrash"

# Deploy the audio library in an isolated copy. Only the additional runtime
# libraries travel with the plugin, outside the read-only AppImage mount.
full="$work/WithAudio"
cp -a "$appdir" "$full"
plugin="$ext/plugins/minecrash_audio.so"
linuxdeploy-x86_64.AppImage --appdir "$full" --library "$plugin"
for library in "$full"/usr/lib/*.so*; do
    name=${library##*/}
    if [[ -f "$library" && ! -e "$appdir/usr/lib/$name" && ! -e "$ext/plugins/$name" ]]; then
        install -m 755 "$library" "$ext/plugins/$name"
    fi
done
for library in "$ext"/plugins/*.so*; do
    patchelf --set-rpath "\$ORIGIN" "$library"
done
test -s "$ext/plugins/libQt6Multimedia.so.6"
test ! -e "$ext/plugins/libQt6Core.so.6"
test -s "$ext/themes/christmas/theme.json"
test -s "$ext/music/christmas/theme.json"

# The desktop entry accepts SVG, but AppImage file managers need a raster icon.
rsvg-convert -w 256 -h 256 "$appdir/minesweeper.svg" -o "$appdir/minesweeper.png"
ln -sfn minesweeper.png "$appdir/.DirIcon"

# linuxdeploy normally leaves both libraries to the host. This executable
# needs newer libstdc++ symbols than the distribution's default GCC provides.
runtimes=(libstdc++.so.6 libgcc_s.so.1)
for library in "${runtimes[@]}"; do
    install -m 755 "$("${CXX:-g++}" -print-file-name="$library")" "$appdir/usr/lib/$library"
    strip --strip-unneeded "$appdir/usr/lib/$library"
done
dependencies=$(ldd "$appdir/usr/bin/minesweeper")
printf '%s\n' "$dependencies"
for library in "${runtimes[@]}"; do
    resolved=$(awk -v lib="$library" '$1 == lib {print $3}' <<< "$dependencies")
    if [[ ! "$resolved" -ef "$appdir/usr/lib/$library" ]]; then
        echo "The executable did not resolve the bundled $library." >&2
        exit 1
    fi
done
appimagetool-x86_64.AppImage --runtime-file "$tools/runtime-x86_64" "$appdir" "$output"
test -s "$appdir/.DirIcon"
test -x "$output"

# Use the base runtime for shared dependencies and the plugin's RUNPATH for EXT.
deps=$(LD_LIBRARY_PATH="$appdir/usr/lib" ldd "$plugin")
printf '%s\n' "$deps"
[[ $deps != *'not found'* ]]
resolved=$(awk '$1 == "libQt6Multimedia.so.6" { print $3 }' <<< "$deps")
[[ "$resolved" -ef "$ext/plugins/libQt6Multimedia.so.6" ]]
tar -C "$work/extra" -czf "$PWD/dist/minecrash-ext-linux-x86_64.tar.gz" minecrash-ext
