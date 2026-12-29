#!/usr/bin/env bash
# Run against unpacked distro packages, before uploading either of them.
set -euo pipefail
base=$1
ext=$2
test -x "$base/usr/bin/minecrash"
grep -Fx 'Exec=minecrash' "$base/usr/share/applications/minecrash.desktop"
test -s "$base/usr/share/icons/hicolor/scalable/apps/minecrash.svg"
test ! -e "$base/usr/share/minecrash"
test ! -e "$ext/usr/bin"
test -z "$(find "$base/usr" -name 'minecrash_audio.*' -print -quit)"
plugin=$(find "$ext/usr" -name minecrash_audio.so -print -quit)
test -s "$plugin"
for theme in music/solfege music/christmas themes/christmas; do
    test -s "$ext/usr/share/minecrash/$theme/theme.json"
done
for icon in cane gift lost santa surprise tree won; do
    test -s "$ext/usr/share/minecrash/themes/christmas/$icon.png"
done

base_libs=$(readelf -d "$base/usr/bin/minecrash")
ext_libs=$(readelf -d "$plugin")
if [[ $base_libs == *libQt6Multimedia* || $ext_libs != *libQt6Multimedia* ]]; then
    echo "Qt Multimedia must be linked only by the EXT plugin." >&2
    exit 1
fi
payload() {
    (cd "$1" && find usr ! -type d -print | sort)
}
duplicates=$(comm -12 <(payload "$base") <(payload "$ext"))
if [[ -n $duplicates ]]; then
    printf 'Overlapping package files:\n%s\n' "$duplicates" >&2
    exit 1
fi
