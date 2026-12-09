#!/usr/bin/env bash
set -euxo pipefail

VERSION="${QCLIP_VERSION:-0.5.0}"
ARCH="arm64"

# Debian 10 (Buster) is archived; point apt to archive.debian.org
if grep -q "buster" /etc/os-release 2>/dev/null; then
    cat > /etc/apt/sources.list << 'EOF'
deb http://archive.debian.org/debian buster main contrib non-free
deb http://archive.debian.org/debian-security buster/updates main contrib non-free
EOF
fi

export DEBIAN_FRONTEND=noninteractive
apt-get -o Acquire::Check-Valid-Until=false update
apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    qtbase5-dev \
    qtbase5-private-dev \
    libqt5x11extras5-dev \
    libqt5sql5-sqlite \
    libx11-dev \
    libxfixes-dev \
    libxtst-dev \
    libxcb1-dev \
    libwayland-dev \
    libwayland-bin \
    dpkg-dev \
    binutils \
    file

rm -rf build dist
mkdir -p build dist

(
    cd build
    cmake .. \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr
)
cmake --build build --parallel "$(nproc)"

echo "=== Binary architecture check ==="
file build/qclip

echo "=== Required GLIBC symbol versions ==="
GLIBC_VERSIONS=$(objdump -T build/qclip | grep -oE 'GLIBC_[0-9]+\.[0-9]+(\.[0-9]+)?' | sort -uV || true)
echo "${GLIBC_VERSIONS}"

MAX_GLIBC=$(echo "${GLIBC_VERSIONS}" | tail -n 1 | sed 's/GLIBC_//')
if [ -n "${MAX_GLIBC}" ]; then
    HIGHEST=$(printf "%s\n2.28\n" "${MAX_GLIBC}" | sort -V | tail -n 1)
    if [ "${HIGHEST}" != "2.28" ]; then
        echo "ERROR: Binary requires GLIBC_${MAX_GLIBC}, exceeding target GLIBC 2.28!" >&2
        exit 1
    fi
fi
echo "OK: Max required GLIBC is ${MAX_GLIBC:-none} (<= 2.28)"

# Assemble .deb package root
PKG_DIR="dist/qclip_${VERSION}_${ARCH}"
rm -rf "${PKG_DIR}"
mkdir -p "${PKG_DIR}/DEBIAN"
DESTDIR="$(pwd)/${PKG_DIR}" cmake --build build --target install
strip --strip-unneeded "${PKG_DIR}/usr/bin/qclip"

INSTALLED_SIZE=$(du -sk "${PKG_DIR}/usr" | awk '{print $1}')

cat > "${PKG_DIR}/DEBIAN/control" << EOF
Package: qclip
Version: ${VERSION}
Section: utils
Priority: optional
Architecture: ${ARCH}
Installed-Size: ${INSTALLED_SIZE}
Maintainer: QClip Contributors
Depends: libqt5core5a, libqt5gui5, libqt5widgets5, libqt5sql5, libqt5sql5-sqlite, libqt5network5, libqt5dbus5, libqt5x11extras5, libx11-6, libxfixes3, libxtst6, libxcb1, libwayland-client0
Description: Lightweight Qt5 clipboard manager for Linux / UOS 20 (ARM64)
 QClip is a fast, native Qt5 clipboard history manager inspired by QcClip,
 built specifically for Linux X11 and UnionTech UOS 20 (aarch64, glibc 2.28).
EOF

chmod 0755 "${PKG_DIR}/DEBIAN"
chmod 0644 "${PKG_DIR}/DEBIAN/control"
chmod 0755 "${PKG_DIR}/usr/bin/qclip"

dpkg-deb --build --root-owner-group "${PKG_DIR}" "dist/qclip_${VERSION}_${ARCH}.deb"
ls -lh "dist/qclip_${VERSION}_${ARCH}.deb"
