#!/bin/sh
set -eu
umask 077
base="$HOME/Library/Application Support/BloodTube"
dir="$base/iina-1.5.2"
manifest="$1/mac.sha256"
verify() { (cd "$1" && /usr/bin/shasum -a 256 -c "$manifest" >/dev/null); }
if [ -d "$dir" ] && verify "$dir"; then exit 0; fi
mkdir -p "$base"
tmp=$(mktemp -d "$base/install.XXXXXXXX")
cleanup() {
    if [ -d "$tmp/mount/IINA.app" ]; then
        hdiutil detach "$tmp/mount" -quiet || return
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT
cd "$tmp"
curl -q -fsSL --proto '=https' --max-time 180 --connect-timeout 12 \
    https://github.com/iina/iina/releases/download/v1.5.2/IINA.v1.5.2.dmg -o runtime.dmg
echo '59f72c0ce3d70f929ced4e4343124705db55fb2aa1acf46d7c8dd1e5b7134b17  runtime.dmg' | shasum -a 256 -c -
mkdir mount libs
hdiutil attach -readonly -quiet -nobrowse -mountpoint "$tmp/mount" runtime.dmg
cp mount/IINA.app/Contents/Frameworks/*.dylib libs/
verify "$tmp/libs"
if [ -d "$dir" ]; then mv "$dir" "$tmp/old"; fi
mv libs "$dir"
