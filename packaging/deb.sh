#!/usr/bin/env bash
set -euo pipefail

# Build both components together so the Qt and GCC ABIs match.
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends cmake g++-16 ninja-build dpkg-dev file \
    qt6-base-dev qt6-tools-dev qt6-l10n-tools qt6-multimedia-dev
export CXX=g++-16
cmake --preset packages -B /tmp/build -DMINECRASH_NATIVE_PACKAGE=ON
cmake --build /tmp/build --parallel 4
cpack --config /tmp/build/CPackConfig.cmake -G DEB -B /dist \
    -D "CPACK_DEBIAN_PACKAGE_RELEASE=$1"

base=(/dist/minecrash_*.deb)
ext=(/dist/minecrash-ext_*.deb)
for pkg in "${base[@]}" "${ext[@]}"; do
    dpkg-deb --info "$pkg"
    dpkg-deb --contents "$pkg"
done
version=$(dpkg-deb -f "${base[0]}" Version)
[[ $(dpkg-deb -f "${ext[0]}" Version) == "$version" ]]
base_deps=$(dpkg-deb -f "${base[0]}" Depends)
ext_deps=$(dpkg-deb -f "${ext[0]}" Depends)
[[ $base_deps != *multimedia* && $base_deps != *minecrash-ext* ]]
[[ $ext_deps == *"minecrash (= $version)"* && $ext_deps == *libqt6multimedia* ]]
dpkg-deb --extract "${base[0]}" /tmp/base
dpkg-deb --extract "${ext[0]}" /tmp/ext
bash packaging/check-native.sh /tmp/base /tmp/ext
