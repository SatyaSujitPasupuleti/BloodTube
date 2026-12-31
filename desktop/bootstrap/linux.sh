#!/bin/sh
set -eu
root=/usr/lib/bloodtube
graphics=$(python3 "$root/graphics.py")
helper=$(/bin/sh "$root/helper.sh") || {
    echo "Unable to install the BloodTube video helper. Check your connection and restart." >&2
    exit 1
}
export PATH="$(dirname "$helper"):$PATH"
export LD_LIBRARY_PATH="$graphics${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$root/BloodTube" "$@"
