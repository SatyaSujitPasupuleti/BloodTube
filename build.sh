#!/bin/bash
set -eu
cd "$(dirname "$0")"
export PATH="$PWD/.blood/bin:$PATH" BLOOD_TOOLCHAIN=local BLOOD_CALLS=off XDG_CACHE_HOME="${TMPDIR:-/tmp}/bloodtube-cache-$UID"
if [[ -z "${DEVELOPER_DIR:-}" && -d /Applications/Xcode.app/Contents/Developer ]]; then
  export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi
mkdir -p out
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for p in ${@:-videos}; do
  name=BloodTube
  if [[ $p == videos && ! -f /opt/homebrew/opt/mpv/include/mpv/render.h ]]; then echo "Install Apple Silicon Homebrew mpv with brew install mpv" >&2; exit 1; fi
  if [[ $p == videos && ! -x .tools/bdlp ]]; then echo "Run scripts/setup-helper.sh first" >&2; exit 1; fi
  case "$p" in
    videos) package=videos ;;
    music) name=BloodMusic; package=legacy/music ;;
    *) echo "Expected videos or music" >&2; exit 2 ;;
  esac
  output="$PWD/out"
  bundle="local.bloodtube.$p"
  if [[ $p == videos ]]; then output="$output/blood-first"; bundle="$bundle.blood-first"; fi
  stage=$(mktemp -d "$work/build.XXXXXXXX")
  export BLOOD_DB="$stage/db"
  mkdir -p "$output"
  app="$stage/$name.app"
  mkdir -p "$app/Contents/MacOS"
  (cd "$package"; blood check; blood lint; blood build -o "$app/Contents/MacOS/$name")
  if [[ $p == videos ]]; then mkdir -p "$app/Contents/Resources"; cp .tools/bdlp "$app/Contents/Resources/bdlp"; fi
  cat > "$app/Contents/Info.plist" <<PLIST
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>$name</string>
<key>CFBundleIdentifier</key><string>$bundle</string>
<key>CFBundleName</key><string>$name</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
  xattr -cr "$app"
  codesign --force --sign - "$app"
  codesign --verify --deep --strict "$app"
  if [[ $p == videos ]]; then
    ditto -c -k --keepParent --noextattr "$app" "$output/$name.zip"
  fi
  ditto --noextattr "$app" "$output/$name.app"
  codesign --verify "$output/$name.app"
done
