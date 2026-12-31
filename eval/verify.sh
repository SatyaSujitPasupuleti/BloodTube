#!/bin/bash
# One fail-fast gate for a Mac with access to a separate desktop.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${BT_EVAL_SPACE:?Set BT_EVAL_SPACE to the managed ID of an inactive desktop}"
client=${1:-classic}
case "$client" in
  desktop)
    python3 desktop/build.py --eval-player
    mkdir -p out/eval
    if [[ ${BT_VERIFY_VISUAL:-0} == 1 ]]; then
      BT_DESKTOP_OUTPUT=out/desktop python3 eval/visual.py
    fi
    ;;
  classic) ./eval/check.sh --player ;;
  *) echo "Expected desktop or classic" >&2; exit 2 ;;
esac
run=$(mktemp out/eval/run.XXXXXXXX)
echo "Local report saved in $run"
extra=(home guide clicks fullscreen language live resize resize4k)
if [[ $client == desktop ]]; then extra+=(pip1080); fi
python3 eval/run.py --client "$client" --space "$BT_EVAL_SPACE" --output "$run" \
    browse 360 720 1080 1440 2160 pip "${extra[@]}"
python3 eval/check.py "$run" --client "$client" --require "${extra[@]}"
