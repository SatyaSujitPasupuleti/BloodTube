#!/bin/sh
# Loaded by the Unix installers. Only the launchers opt into progress records.
progress() {
    if [ "${BT_SETUP_PROGRESS:-}" = 1 ]; then
        printf 'BT %s\n' "$*"
    fi
}

download() {
    # Byte totals refer to the exact archives pinned by the calling installer.
    progress "download 0 $3"
    curl -q -fsSL --proto '=https' --max-time "$4" --connect-timeout 12 "$1" -o "$2" &
    transfer=$!
    trap 'kill "$transfer" 2>/dev/null || :; exit 1' TERM INT
    if [ "${BT_SETUP_PROGRESS:-}" = 1 ]; then
        while kill -0 "$transfer" 2>/dev/null; do
            if [ -f "$2" ]; then progress "download $(wc -c < "$2") $3"; fi
            sleep 0.15
        done
    fi
    wait "$transfer" || { progress network; return 1; }
    trap - TERM INT
    progress "download $3 $3"
    progress verify
}
