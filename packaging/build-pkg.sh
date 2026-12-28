#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
VERSION="${VERSION:-1.0.0}"
ROOT="$(pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
STAGE="$WORK/stage"

gmake clean
gmake
gmake install DESTDIR="$STAGE" PREFIX=/usr/local
strip "$STAGE/usr/local/bin/QSDesktop"

dep() {
    printf '  %s: {origin: "%s", version: "%s"}\n' "$1" "$(pkg query %o "$1")" "$(pkg query %v "$1")"
}

{
    cat <<MAN
name: qsdesktop
version: "$VERSION"
origin: x11/qsdesktop
comment: "Minimalist desktop icons for X11"
desc: "Minimalist desktop icons for X11"
maintainer: "quardinimus@gmail.com"
www: "https://github.com/QSBSD/QSDesktop"
prefix: /usr/local
licenselogic: single
licenses: [BSD2CLAUSE]
deps: {
MAN
    dep libxcb
    echo '}'
} > "$WORK/+MANIFEST"

cat > "$WORK/plist" <<PL
bin/QSDesktop
share/applications/qsdesktop.desktop
share/doc/qsdesktop/LICENSE
share/doc/qsdesktop/config.conf.example
PL

mkdir -p "$ROOT/dist"
pkg create -M "$WORK/+MANIFEST" -p "$WORK/plist" -r "$STAGE" -o "$ROOT/dist"
cp "$STAGE/usr/local/bin/QSDesktop" "$ROOT/dist/QSDesktop-freebsd-$(uname -p)"
