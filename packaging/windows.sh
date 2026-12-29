#!/usr/bin/env bash
set -euo pipefail

work=$(mktemp -d "$PWD/build/windows.XXXXXXXX")
base="$work/base/Minesweeper"
ext="$work/extra/Minesweeper/minecrash-ext"
dist="$PWD/dist"
mkdir -p "$dist"
cmake --install build/packages --component Base --prefix "$base" --strip
cmake --install build/packages --component Ext --prefix "$work/extra/Minesweeper" --strip
windeployqt6 --release --no-compiler-runtime --no-translations "$base/minesweeper.exe"

# Resolve MSYS2 imports transitively. The base DLLs are already available
# beside the executable and must not be copied into the removable plugin folder.
bundle_imports() {
    local stage=$1 i imports dll
    local -a pending
    mapfile -t pending < <(find "$stage" -type f \( -iname '*.exe' -o -iname '*.dll' \))
    for ((i = 0; i < ${#pending[@]}; i++)); do
        imports=$(objdump -p "${pending[i]}" | awk '/DLL Name:/ { sub(/\r$/, "", $3); print $3 }')
        while read -r dll; do
            if [[ -f "$MINGW_PREFIX/bin/$dll" && ! -f "$base/$dll" && ! -f "$stage/$dll" ]]; then
                cp "$MINGW_PREFIX/bin/$dll" "$stage/"
                pending+=("$stage/$dll")
            fi
        done <<< "$imports"
    done
}
bundle_imports "$base"
bundle_imports "$ext/plugins"

for file in minesweeper.exe Qt6Core.dll Qt6Gui.dll Qt6Widgets.dll platforms/qwindows.dll libstdc++-6.dll; do
    test -s "$base/$file"
done
test ! -e "$base/Qt6Multimedia.dll"
test ! -e "$base/minecrash-ext"
test -s "$ext/plugins/minecrash_audio.dll"
test -s "$ext/plugins/Qt6Multimedia.dll"
test ! -e "$ext/plugins/Qt6Core.dll"
test -s "$ext/themes/christmas/theme.json"
test -s "$ext/music/christmas/theme.json"

# Extract both ZIPs into the same directory to merge their Minesweeper folders.
(cd "$work/base" && zip -q -r "$work/minecrash-windows-x86_64.zip" Minesweeper)
(cd "$work/extra" && zip -q -r "$work/minecrash-ext-windows-x86_64.zip" Minesweeper)
for file in "$work"/*.zip; do
    unzip -tq "$file"
    mv "$file" "$dist/"
done
