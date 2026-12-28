#!/usr/bin/env bash
set -euo pipefail

stage="$PWD/build/windows/Minesweeper"
archive="$PWD/dist/minesweeper-windows-x86_64.zip"
mkdir -p "$PWD/dist"
cmake --install build/release --prefix "$stage" --strip
windeployqt6 --release --no-compiler-runtime --no-translations "$stage/minesweeper.exe"

# MSYS2 supplies Qt and its dependencies as separate shared libraries. Follow
# the imports of every deployed plugin as well as those of the executable.
mapfile -t pending < <(find "$stage" -type f \( -iname '*.exe' -o -iname '*.dll' \))
for ((i = 0; i < ${#pending[@]}; i++)); do
    imports=$(objdump -p "${pending[i]}" | awk '/DLL Name:/ { sub(/\r$/, "", $3); print $3 }')
    while read -r dll; do
        if [[ -f "$MINGW_PREFIX/bin/$dll" && ! -f "$stage/$dll" ]]; then
            cp "$MINGW_PREFIX/bin/$dll" "$stage/"
            pending+=("$stage/$dll")
        fi
    done <<< "$imports"
done

for file in minesweeper.exe Qt6Core.dll Qt6Gui.dll Qt6Widgets.dll platforms/qwindows.dll libstdc++-6.dll; do
    test -s "$stage/$file"
done
cd "$stage/.."
zip -q -r "$archive" Minesweeper
unzip -tq "$archive"
