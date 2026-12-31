#!/bin/bash
set -euo pipefail
sudo apt-get update -qq
sudo apt-get install -y curl clang-19 lld-19 libmpv-dev libwayland-dev libxkbcommon-dev \
    libxcb1-dev libxcb-randr0-dev libharfbuzz-dev libfontconfig-dev libfreetype-dev \
    libdbus-1-dev mesa-vulkan-drivers xvfb xauth xdotool
echo 'BLOOD_CC=clang-19' >> "$GITHUB_ENV"
sh scripts/install-blood.sh --version 0.0.25 --root "$PWD/.blood"
mkdir -p .tools
cd "$RUNNER_TEMP"
curl -fsSL https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1/wgpu-linux-x86_64-release.zip -o wgpu.zip
echo '95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a  wgpu.zip' | sha256sum -c -
unzip -q wgpu.zip -d wgpu
sudo cp -R wgpu/include/. /usr/local/include/
sudo cp wgpu/lib/libwgpu_native.so /usr/local/lib/
sudo ldconfig
curl -fsSL https://github.com/extoci/bdlp/releases/download/v0.4.0/bdlp-linux-x64.tar.gz -o helper.tar.gz
echo 'e4894388ff9bb524defafcc94aefeecb2ff5dc3e9261e0dc6ddb9dd0f459c118  helper.tar.gz' | sha256sum -c -
tar -xzf helper.tar.gz -C "$GITHUB_WORKSPACE/.tools" bdlp
echo "$GITHUB_WORKSPACE/.tools" >> "$GITHUB_PATH"
