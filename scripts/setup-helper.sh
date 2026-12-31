#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p .tools
cd .tools
curl -fsSL https://github.com/extoci/bdlp/releases/download/v0.4.0/bdlp-macos-arm64.tar.gz -o bdlp.tar.gz
echo 'cb437629f2ccc5681130c05217f4c12ccbff6f8d93814bf93e00ab8d690e4962  bdlp.tar.gz' | shasum -a 256 -c -
tar xzf bdlp.tar.gz bdlp
