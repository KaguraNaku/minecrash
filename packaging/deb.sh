#!/usr/bin/env bash
set -euo pipefail

# Build inside the target distribution so dpkg-shlibdeps sees its own Qt and GCC.
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends cmake g++-16 ninja-build dpkg-dev file \
    qt6-base-dev qt6-tools-dev qt6-l10n-tools
export CXX=g++-16
cmake --preset release -B /tmp/build -DMINECRASH_NATIVE_PACKAGE=ON
cmake --build /tmp/build --parallel 4
cpack --config /tmp/build/CPackConfig.cmake -G DEB -B /dist \
    -D "CPACK_DEBIAN_PACKAGE_RELEASE=$1"
dpkg-deb --info /dist/*.deb
dpkg-deb --contents /dist/*.deb
dpkg-deb --extract /dist/*.deb /tmp/package
test -x /tmp/package/usr/bin/minecrash
grep -Fx 'Exec=minecrash' /tmp/package/usr/share/applications/minecrash.desktop
test -s /tmp/package/usr/share/icons/hicolor/scalable/apps/minecrash.svg
