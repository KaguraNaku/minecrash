#!/usr/bin/env bash
set -euo pipefail

stage="$PWD/build/macos"
app="$stage/minesweeper.app"
dmg="$PWD/dist/minesweeper-macos-arm64.dmg"
mkdir -p "$PWD/dist"
cmake --install build/release --prefix "$stage"
runtime_dir=$(dirname "$("$CXX" -print-file-name=libstdc++.6.dylib)")
"$(brew --prefix qtbase)/bin/macdeployqt" "$app" -libpath="$runtime_dir" -no-codesign

test -f "$app/Contents/PlugIns/platforms/libqcocoa.dylib"
if otool -L "$app/Contents/MacOS/minesweeper" | grep -E '[[:space:]]/(opt/homebrew|usr/local)/'; then
    echo 'The executable still links to libraries on the build machine.' >&2
    exit 1
fi

# Ad-hoc signing lets the package retain valid local signatures after deployment.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
ln -s /Applications "$stage/Applications"
hdiutil create -volname Minesweeper -srcfolder "$stage" -format UDZO "$dmg"
hdiutil verify "$dmg"
