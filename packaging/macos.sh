#!/usr/bin/env bash
set -euo pipefail

stage="$PWD/build/macos"
app="$stage/minesweeper.app"
dmg="$PWD/dist/minesweeper-macos-arm64.dmg"
mkdir -p "$PWD/dist"
cmake --install build/release --prefix "$stage"
runtime_dir=$(dirname "$("$CXX" -print-file-name=libstdc++.6.dylib)")
"$(brew --prefix qtbase)/bin/macdeployqt" "$app" -no-codesign \
    -libpath="$runtime_dir" -libpath="$(brew --prefix qtsvg)/lib" \
    2>&1 | tee build/macdeployqt.log
# macdeployqt can report missing plugin dependencies but still exit successfully.
if grep -q '^ERROR:' build/macdeployqt.log; then
    exit 1
fi

otool -L "$app/Contents/MacOS/minesweeper" | tee build/macos-dependencies.txt
for file in PlugIns/platforms/libqcocoa.dylib Frameworks/libstdc++.6.dylib; do
    if [[ ! -s "$app/Contents/$file" ]]; then
        echo "Missing from the app bundle: $file" >&2
        exit 1
    fi
done
if grep -qE '[[:space:]]/(opt/homebrew|usr/local)/' build/macos-dependencies.txt; then
    echo 'The executable still links to libraries on the build machine.' >&2
    exit 1
fi

# Ad-hoc signing lets the package retain valid local signatures after deployment.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
ln -s /Applications "$stage/Applications"
hdiutil create -volname Minesweeper -srcfolder "$stage" -format UDZO "$dmg"
hdiutil verify "$dmg"
