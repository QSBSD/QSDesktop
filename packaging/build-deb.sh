#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
VERSION="${VERSION:-1.0.0}"
ARCH="$(dpkg --print-architecture)"
ROOT="$(pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
STAGE="$WORK/stage"

make clean
make
make install DESTDIR="$STAGE" PREFIX=/usr
strip "$STAGE/usr/bin/QSDesktop"
mv "$STAGE/usr/share/doc/qsdesktop/LICENSE" "$STAGE/usr/share/doc/qsdesktop/copyright"

mkdir -p "$WORK/debian" "$STAGE/DEBIAN" "$ROOT/dist"
printf 'Source: qsdesktop\n\nPackage: qsdesktop\nArchitecture: any\n' > "$WORK/debian/control"
DEPS="$(cd "$WORK" && dpkg-shlibdeps -O stage/usr/bin/QSDesktop | sed -n 's/^shlibs:Depends=//p')"

cat > "$STAGE/DEBIAN/control" <<CTL
Package: qsdesktop
Version: $VERSION
Architecture: $ARCH
Maintainer: QSBSD <quardinimus@gmail.com>
Homepage: https://github.com/QSBSD/QSDesktop
Depends: $DEPS
Section: x11
Priority: optional
Description: Minimalist desktop icons for X11
CTL

chmod -R u=rwX,go=rX "$STAGE"
dpkg-deb --root-owner-group --build "$STAGE" "$ROOT/dist/qsdesktop_${VERSION}_${ARCH}.deb"
cp "$STAGE/usr/bin/QSDesktop" "$ROOT/dist/QSDesktop-linux-$ARCH"
