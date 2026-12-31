#!/bin/sh
# Print only the verified executable path to stdout.
set -eu
umask 077
. "$(dirname "$0")/download.sh"
version=v0.4.0
case "$(uname -s)-$(uname -m)" in
  Darwin-arm64)
    dir="$HOME/Library/Application Support/BloodTube/$version"
    platform=macos-arm64
    bytes=4127814
    archive=cb437629f2ccc5681130c05217f4c12ccbff6f8d93814bf93e00ab8d690e4962
    binary=1b4a54d72a19097d9675971b5df5d68c4d020b39d9410edd4384c72f49a5ad9d
    digest() { /usr/bin/shasum -a 256 < "$1"; }
    ;;
  Linux-x86_64)
    dir="${XDG_DATA_HOME:-$HOME/.local/share}/bloodtube/$version"
    platform=linux-x64
    bytes=4363294
    archive=e4894388ff9bb524defafcc94aefeecb2ff5dc3e9261e0dc6ddb9dd0f459c118
    binary=73264609e8b5ad3dafa99a139c59b624495e109f26e82aced3691ca15367fb20
    digest() { sha256sum < "$1"; }
    ;;
  *) exit 1 ;;
esac
check() {
    sum=$(digest "$1") || return 1
    [ "${sum%% *}" = "$2" ]
}
mkdir -p "$dir"
if ! [ -x "$dir/bdlp" ] || ! check "$dir/bdlp" "$binary"; then
    tmp=$(mktemp -d "$dir/install.XXXXXXXX")
    trap 'rm -rf "$tmp"' EXIT
    download "https://github.com/extoci/bdlp/releases/download/$version/bdlp-$platform.tar.gz" "$tmp/archive" "$bytes" 30
    check "$tmp/archive" "$archive" || { progress damaged; exit 1; }
    progress install
    tar -xzOf "$tmp/archive" bdlp > "$tmp/bdlp"
    check "$tmp/bdlp" "$binary"
    chmod 700 "$tmp/bdlp"
    mv -f "$tmp/bdlp" "$dir/bdlp"
fi
printf '%s\n' "$dir/bdlp"
