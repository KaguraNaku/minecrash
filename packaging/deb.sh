#!/usr/bin/env bash
set -euo pipefail

# Build both components together so the Qt and GCC ABIs match.
export DEBIAN_FRONTEND=noninteractive
packages=(cmake ninja-build dpkg-dev file qt6-base-dev qt6-tools-dev qt6-l10n-tools qt6-multimedia-dev)
if [[ $1 == *debian13 ]]; then
    # The GCC image supplies C++26, but stock Trixie only ships libstdc++ 14.
    # Keep the static C++ symbols private so Qt can use the system runtime.
    grep -qx 'VERSION_CODENAME=trixie' /etc/os-release
    export CXX=/usr/local/bin/g++
    export LDFLAGS='-Wl,--as-needed -static-libstdc++ -Wl,--exclude-libs,libstdc++.a'
else
    packages+=(g++-16)
    export CXX=g++-16
fi
apt-get update
apt-get install -y --no-install-recommends "${packages[@]}"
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
