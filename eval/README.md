# BloodTube regression checks

Run these commands from the repository root after the [build prerequisites](../README.md#build) are installed. The release app has no automation flags. The evaluation executable compiles the same player and a separate delegate in a temporary Blood package, with its own bundle identifier. It mutes audio and skips history writes.

For the standalone Classic client, set `BT_EVAL_SPACE` as described below and run `./eval/verify.sh`. It builds the harness, runs the offline checks and all 15 live scenarios, then compares performance with the budget. It returns a nonzero status on failure. Reports stay under the ignored `out/eval/` directory.

## Blood Desktop on macOS

Set `BT_EVAL_SPACE` to an inactive managed desktop ID. Run `make parity` for a complete migration pass. It checks the offline tests first, builds the Desktop runner once, compares all nine Classic fixtures and runs the 16 live cases against the checked-in budget. Keep that checkout and runner unchanged until the pass finishes. The gate fingerprints sources, tests and build scripts at the start and end, including uncommitted source files. Each pass creates a new report. A failure stops the gate, so individual reruns can diagnose a failure without replacing the complete result.

For individual stages, use a separate output file for each pass.

```sh
./eval/verify.sh desktop
python3 eval/visual.py
python3 eval/run.py --client desktop --space "$BT_EVAL_SPACE" --output "$(mktemp)" pip1080
```

The first command builds a separate Desktop evaluation bundle, runs its Blood tests and all 16 playback and interaction cases, and applies the existing performance budgets. It rejects a window if the evaluation controller owns the window delegate instead of Blood, or if either video surface is outside the player. The evaluation subclass isolates preferences and allows playback on an inactive Space. The final case (also runnable separately as shown above) presses the PiP control at 1080p and checks AVKit activation and playback through a search using AVPlayer. The main suite checks 4K system PiP using libmpv. Small native PiP overlays can appear on all Spaces.

The visual gate needs a Git checkout with commit `06dbb5d` and the Desktop evaluation bundle. It builds the frozen Classic revision in a temporary directory, renders the same deterministic fixtures in both clients, and compares raw pixels. The PNGs are kept under `out/eval/visual-*`. Video frames and remote artwork are excluded. The gate covers Featured, Favorites, History, Subscriptions, Search, Channel, Guide, Player and Live TV. It does not test changing playback frames, sheet animations or the system-provided PiP chrome.

## Portable core

Run `python3 eval/core.py` (Windows `py -3 eval/core.py`) with Blood 0.0.25 installed locally or on PATH. It copies only the Blood core into an isolated temporary directory and runs check and test. The Mac gate also tests this package as part of the workspace.

## Offline gate

```sh
./eval/check.sh
```

This checks the Blood package, queue boundaries and stream ranking, then compiles and runs the guide, video detail and PiP geometry checks. The geometry case compares every pixel of eight synthetic frames with distinct edge markers. Any failure stops the command. Use this gate before merging source changes.

## Playback and performance

```sh
./eval/check.sh --player
run=$(mktemp)
python3 eval/run.py --space "$BT_EVAL_SPACE" --output "$run"
python3 eval/check.py "$run"
```

Set BT_EVAL_SPACE to the numeric managed ID of an inactive desktop on your Mac. It is not the desktop's ordinal number. The harness refuses to run without an inactive desktop. Only the evaluation executable uses the private window placement API. A native PiP overlay can briefly appear across desktops.

The default suite runs browsing, 360p, 720p, 1080p, 1440p, 2160p and system PiP in sequence using the public Big Buck Bunny video. It warms up for seven seconds and compares both ends of an eleven-second interval. The observed height must stay at the target and playback must advance at least nine seconds. The libmpv cases require audio, at least 54 submitted frames per media second, bounded decoder and output drops, and no additional pool misses or display backpressure. The system PiP check also requires ongoing browsing and correctly proportioned buffers. Submitted frames do not measure physical refresh.

The checker rejects missing and duplicate rows. The default reference in budget.json retains only CPU and memory numbers from the previous baseline. A regression exceeds the larger of 35% or 10 CPU percentage points / 64 MiB. CPU aggregates the process tree, with one logical core at 100%. Memory is summed resident size and can double-count shared pages. To compare similar machines and OS versions, pass a previous complete local JSONL file as the second argument to check.py. Never commit raw runs, browser profiles or credentials.

## Focused checks

```sh
python3 eval/run.py --space "$BT_EVAL_SPACE" --output "$(mktemp)" home guide clicks fullscreen language live resize resize4k
```

These cover home topics, guide navigation, search and channel links, favorites, audio-language switching, Live TV switching and advancement, fullscreen controls, and captioned AppKit player resizing and restoration at 1080p and 4K. The two resize cases use 320, 512, 720 and 384 point widths. The runner exits nonzero on a case failure. Use the complete suite for the performance checker.

For a separate Chrome comparison, run `node eval/chrome.mjs "$(mktemp)" 360 720 1080 1440 2160` in a desktop session. It opens a visible muted browser using a disposable profile. This comparison is optional and Chrome may use a different codec.

To add a check, put pure assertions in tests/macos/Rules.blood or a native fixture linked by check.sh in the disposable package. For a live scenario, extend macos/Player.m and register its case in run.py. Keep fixtures and window automation inside this directory.

### Portable window comparison

Run `python desktop/build.py --visual-client` on each target to build a separate, unbundled Visual executable. Set `BT_VISUAL_CASE` to Featured, Search, Channel, Favorites, History, Subscriptions, Guide, Player or Live. It uses the clips and playback time in `macos/Visual.h` with the production drawing functions. The Motion case additionally renders a moving libmpv test source. Keep the client area at 1210 × 720 logical points when the display allows it.

Name each client-area capture after its case, for example `Featured.png`. Run `python eval/compare.py MAC_DIR WINDOWS_DIR LINUX_DIR review.html` to produce a local side-by-side sheet. Review the rows, navigation, playback controls and channel dial at each system’s actual size. This checks capture presence and size. It does not score pixel equality across fonts or replace the Mac Classic hash gate. The review file embeds the screenshots and should remain outside version control.
