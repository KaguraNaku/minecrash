#!/usr/bin/env bash
set -euo pipefail

work=${1:-$(mktemp -d "$PWD/build/macos.XXXXXXXX")}
stage="$work/base"
app="$stage/minesweeper.app"
full="$work/full/minesweeper.app"
ext="$work/extra/minecrash-ext"
dmg="$PWD/dist/minecrash-macos-arm64.dmg"
mkdir -p "$PWD/dist" "$work/full"
cmake --install build/packages --component Base --prefix "$stage"
cmake --install build/packages --component Ext --prefix "$work/extra"

# The base needs the Cocoa platform plugin, but no audio frameworks.
qtbin="$(brew --prefix qtbase)/bin"
plugins=$("$qtbin/qmake" -query QT_INSTALL_PLUGINS)
cocoa="Contents/PlugIns/platforms/libqcocoa.dylib"
mkdir -p "$(dirname "$app/$cocoa")"
install -m 755 "$plugins/platforms/libqcocoa.dylib" "$app/$cocoa"
printf '[Paths]\nPlugins = PlugIns\n' > "$app/Contents/Resources/qt.conf"
runtime_dir=$(dirname "$("$CXX" -print-file-name=libstdc++.6.dylib)")
deploy() {
    local bundle=$1 log=$2
    shift 2
    "$qtbin/macdeployqt" "$bundle" -no-codesign -no-plugins \
        -executable="$bundle/$cocoa" -libpath="$runtime_dir" "$@" 2>&1 | tee "$log"
    if grep -q '^ERROR:' "$log"; then
        echo "macdeployqt could not resolve all dependencies" >&2
        exit 1
    fi
}

# Deploy the audio plugin only into a temporary copy. Extract the additional
# frameworks without modifying the independently signed application.
ditto "$app" "$full"
plugin=minecrash_audio.dylib
cp "$ext/plugins/$plugin" "$full/Contents/PlugIns/"
deploy "$app" "$work/base.log"
deploy "$full" "$work/ext.log" -executable="$full/Contents/PlugIns/$plugin" \
    -libpath="$(brew --prefix qtmultimedia)/lib"
cp "$full/Contents/PlugIns/$plugin" "$ext/plugins/$plugin"
mkdir -p "$ext/Frameworks"
for library in "$full"/Contents/Frameworks/*; do
    name=${library##*/}
    if [[ ! -e "$app/Contents/Frameworks/$name" ]]; then
        ditto "$library" "$ext/Frameworks/$name"
    fi
done

# Redirect references to optional frameworks relative to the loading binary.
# Shared Qt/GCC libraries continue to resolve inside the base app.
relocate() {
    local binary=$1 path relative prefix reference destination
    path=${binary#"$ext"/}
    prefix=@loader_path
    while [[ $path == */* ]]; do
        prefix+=/..
        path=${path#*/}
    done
    while IFS= read -r reference; do
        case "$reference" in
            @rpath/*) relative=${reference#@rpath/} ;;
            @executable_path/../Frameworks/*) relative=${reference#@executable_path/../Frameworks/} ;;
            @loader_path/*)
                relative=${reference#@loader_path/}
                while [[ $relative == ../* ]]; do relative=${relative#../}; done
                relative=${relative#Frameworks/}
                ;;
            /usr/local/*|/opt/homebrew/*)
                echo "Undeployed dependency: $reference" >&2
                exit 1
                ;;
            *) continue ;;
        esac
        if [[ "$binary" -ef "$ext/Frameworks/$relative" ]]; then
            continue
        elif [[ -f "$ext/Frameworks/$relative" ]]; then
            destination="$prefix/Frameworks/$relative"
        elif [[ -f "$app/Contents/Frameworks/$relative" ]]; then
            destination="@executable_path/../Frameworks/$relative"
        else
            echo "Unresolved dependency of $binary: $reference" >&2
            exit 1
        fi
        if [[ $destination != "$reference" ]]; then
            install_name_tool -change "$reference" "$destination" "$binary"
        fi
    done < <(otool -L "$binary" | awk 'NR > 1 {print $1}')
}
while IFS= read -r -d '' binary; do
    if [[ $(file -b "$binary") == *Mach-O* ]]; then
        relocate "$binary"
    fi
done < <(find "$ext/Frameworks" "$ext/plugins" -type f -print0)

main="$app/Contents/MacOS/minesweeper"
test -s "$app/$cocoa"
test -s "$app/Contents/Frameworks/libstdc++.6.dylib"
test ! -e "$app/Contents/Frameworks/QtMultimedia.framework"
test -s "$ext/Frameworks/QtMultimedia.framework/QtMultimedia"
test ! -e "$ext/Frameworks/QtCore.framework"
test -s "$ext/themes/christmas/theme.json"
test -s "$ext/music/christmas/theme.json"
otool -L "$main" "$app/$cocoa" "$ext/plugins/$plugin" | tee "$work/dependencies.txt"
if grep -qE '[[:space:]]/(opt/homebrew|usr/local)/' "$work/dependencies.txt"; then
    echo 'A bundled binary still links to libraries on the build machine.' >&2
    exit 1
fi

# The ZIP can be removed independently. No post-install changes to the app.
for item in "$ext"/Frameworks/* "$ext/plugins/$plugin" "$app"; do
    codesign --force --deep --sign - "$item"
    codesign --verify --deep --strict "$item"
done
ditto -c -k --keepParent "$ext" "$PWD/dist/minecrash-ext-macos-arm64.zip"
ln -s /Applications "$stage/Applications"
hdiutil create -volname Minecrash -srcfolder "$stage" -format UDZO "$dmg"
hdiutil verify "$dmg"
