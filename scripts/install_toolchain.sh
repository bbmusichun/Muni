#!/bin/sh
# SPDX-License-Identifier: MIT
# Install the open pi32v2 LLVM toolchain, pinned by release asset and SHA-256.
# The archive is downloaded, never committed. PI32V2_DEST may be set; default
# is .toolchain inside this repository.
set -eu
VERSION="pi32v2-23.1.6-2"
BASE="https://github.com/jvitkauskas/pi32v2-llvm/releases/download/$VERSION"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DESTROOT="${PI32V2_DEST:-$ROOT/.toolchain}"

os="$(uname -s)"
arch="$(uname -m)"
case "$os/$arch" in
    Darwin/arm64)  asset="pi32v2-llvm-23.1.6-2-macos-arm64"; sha256="15fec313f90cfe15d8eb5e897059e2c679c844393c579f8b65b34567f4c2f513" ;;
    Darwin/x86_64) asset="pi32v2-llvm-23.1.6-2-macos-x64";   sha256="1254ade18b3f537009fbcfb35d230bfbf17b4fb48b43e5f56ce3fa8b391798b5" ;;
    Linux/x86_64)  asset="pi32v2-llvm-23.1.6-2-linux-x64";   sha256="b9aa6878a3e9863d54f7dea96ec5dd2e4f438b02a1503f7b042fa601bb5e4c22" ;;
    Linux/aarch64) asset="pi32v2-llvm-23.1.6-2-linux-arm64"; sha256="db3ddf80182c281179a9a97eb499828621c2d0e436824557d60e23fb1e89e1a2" ;;
    *) echo "unsupported host for pinned pi32v2 LLVM: $os/$arch" >&2; exit 1 ;;
esac

DEST="$DESTROOT/$asset"
if [ -x "$DEST/bin/pi32v2-clang" ] && [ -x "$DEST/bin/pi32v2-ld" ]; then
    ln -sfn "$asset" "$DESTROOT/current"
    echo "PI32V2_TOOLCHAIN=$DEST"
    exit 0
fi

mkdir -p "$DESTROOT"
TMPD="$(mktemp -d "$DESTROOT/.download.XXXXXX")"
trap 'rm -rf "$TMPD"' EXIT
ARCHIVE="$TMPD/$asset.tar.xz"
echo "downloading open pi32v2 LLVM $VERSION for $os/$arch"
curl -fL --retry 3 -o "$ARCHIVE" "$BASE/$asset.tar.xz"
if command -v sha256sum >/dev/null 2>&1; then
    GOT="$(sha256sum "$ARCHIVE" | cut -d' ' -f1)"
else
    GOT="$(shasum -a 256 "$ARCHIVE" | cut -d' ' -f1)"
fi
if [ "$GOT" != "$sha256" ]; then
    echo "toolchain checksum mismatch" >&2
    echo "expected $sha256" >&2
    echo "got      $GOT" >&2
    exit 1
fi
mkdir "$TMPD/extract"
tar -xJf "$ARCHIVE" -C "$TMPD/extract"
rm -rf "$DEST"
mv "$TMPD/extract/$asset" "$DEST"
ln -sfn "$asset" "$DESTROOT/current"
[ -x "$DEST/bin/pi32v2-clang" ] || { echo "missing $DEST/bin/pi32v2-clang" >&2; exit 1; }
[ -x "$DEST/bin/pi32v2-ld" ] || { echo "missing $DEST/bin/pi32v2-ld" >&2; exit 1; }
echo "PI32V2_TOOLCHAIN=$DEST"
