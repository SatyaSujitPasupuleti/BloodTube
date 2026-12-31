#!/bin/bash
# Build from the current sources in a disposable package. No production flags.
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH="$PWD/.blood/bin:$PATH" BLOOD_TOOLCHAIN=local BLOOD_CALLS=off XDG_CACHE_HOME="$PWD/.cache"
if [[ -z "${DEVELOPER_DIR:-}" && -d /Applications/Xcode.app/Contents/Developer ]]; then
  export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi
tmp=$(mktemp -d)
work="$tmp/source"
trap 'rm -rf "$tmp"' EXIT
export BLOOD_DB="$tmp/db"
mkdir -p "$work/videos" "$work/core"
cp core/*.blood "$work/core/"
cp workspace.blood "$work/"
cp -R videos/{account,browser,live,playback,ui} "$work/videos/"
cp videos/*.h videos/*.blood videos/Native.m "$work/videos/"
cat tests/macos/Rules.blood >> "$work/videos/main.blood"
cat tests/macos/{GuideTests,VideoDetailsTests,PiPGeometry}.m >> "$work/videos/Native.m"
sed -i '' 's/"launch",/"bt_test_PiP", "bt_test_Guide", "bt_test_VideoDetails", "launch",/' "$work/videos/package.blood"
(cd "$work/videos"; blood check; blood test)
cp videos/{Native.m,package.blood} "$work/videos/"
if [[ ${1:-} == --player ]]; then
  app="$work/BloodTubeEval.app"
  mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
  cp desktop/bootstrap/helper.sh desktop/bootstrap/download.sh "$app/Contents/Resources/"
  cp eval/macos/*.h "$work/videos/"
  mv "$work/videos/Native.m" "$work/videos/Application.m"
  cp eval/macos/Player.m "$work/videos/Native.m"
  cp videos/main.blood "$work/videos/"
  (cd "$work/videos"; blood build -o "$app/Contents/MacOS/BloodTubeEval")
  cat > "$app/Contents/Info.plist" <<'PLIST'
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>BloodTubeEval</string>
<key>CFBundleIdentifier</key><string>local.bloodtube.eval</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>LSUIElement</key><true/>
</dict></plist>
PLIST
  xattr -cr "$app"
  codesign --force --sign - "$app"
  mkdir -p out/eval
  ditto --noextattr "$app" out/eval/BloodTubeEval.app
fi
