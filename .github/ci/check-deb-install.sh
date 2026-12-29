#!/usr/bin/env bash
# Run in a clean runtime image with only the two release packages mounted.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive LC_ALL=C
apt-get update
apt-get -s install --no-install-recommends /dist/minecrash_*.deb
apt-get -s install --no-install-recommends /dist/*.deb

# A compiler image can hide missing or incompatible libraries on Debian 13.
if grep -qx 'VERSION_CODENAME=trixie' /etc/os-release; then
    check_linkage() {
        local deps
        deps=$(ldd -r "$1" 2>&1) || { echo "$deps" >&2; return 1; }
        printf '%s\n' "$deps"
        [[ $deps != *'not found'* && $deps != *'undefined symbol'* ]]
    }
    apt-get install -y --no-install-recommends /dist/minecrash_*.deb
    check_linkage /usr/bin/minecrash
    apt-get install -y --no-install-recommends /dist/minecrash-ext_*.deb
    plugin=$(dpkg-query -L minecrash-ext | grep '/minecrash_audio\.so$')
    check_linkage "$plugin"
fi
