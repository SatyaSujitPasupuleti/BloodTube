# BloodTube native audit at 9789582

**Keep roughly 900 lines of Apple integration as a planning allowance** if the goal is to preserve AVPlayer, embedded playback, system PiP with captions, window behavior and secure storage while rebuilding the presentation in Blood. Allow roughly 700–1,200 for that category, plus the remaining interface to Blood. This is a judgment about responsibilities in today's source. There is no defensible minimum number of lines that must use Objective-C syntax. Even CoreVideo and Keychain have C interfaces. The practical reason to keep a small Objective-C host is object ownership, delegate protocols, blocks and callback lifetimes.

**Keeping today's AppKit presentation changes the answer substantially.** About 2,644 lines (69% of the native count) are Apple integration or presentation, before bridge overhead. Only about 630 look like shared application work, and some of those require new services. Moving the easy parts alone will not deliver 80–90% Blood.

## Accounting

I reproduced `python3 scripts/code_share.py` at this revision. The 27 files below have 3,959 physical lines, 3,844 after skipping blanks and lines beginning with // after whitespace. The script includes headers, braces, declarations and both mount and standalone launch paths. It excludes tests, manifests, evaluation hosts, legacy clients, dependencies and runtime implementation. This is a source inventory, not a linked binary analysis. The macOS scope has 7,777 Blood lines including 6,863 shared core lines. Adding 441 portable lines gives 8,218 across clients. These correspond to 66.92% and 68.13% respectively. Neither measures feature parity or actual core usage.

File totals are exact. Other columns allocate mixed functions by estimated primary responsibility, rounded to whole lines to reconcile the totals. Treat small differences as noise. A line that invokes a Blood decision and updates a button counts as UI. A line that owns a sample buffer counts as Apple even when the API is C.

* **Apple** covers platform services and media or window integration retained under the assumptions above.
* **Shared** covers data, orchestration and service calls suitable for Blood. Some disappear when Blood owns state.
* **C** covers non-Apple-specific external interfaces and related wrappers, including platform variants of socket and loader APIs. These require bindings or replacement, with no inherent Objective-C requirement.
* **Bridge** covers declarations, conversions and marshaling. Deleting these lines usually changes both sides of the boundary.
* **UI** covers presentation replaceable by building a different renderer or widget tree. Preserving exact native behavior makes much of this necessary today.

| File under videos | Total | Apple | Shared | C | Bridge | UI | Main evidence |
|---|---:|---:|---:|---:|---:|---:|---|
| Core.h | 116 | 0 | 0 | 0 | 116 | 0 | Blood exports and C enums |
| Model.h | 43 | 0 | 10 | 0 | 33 | 0 | Row IDs and JSON buffer adapters |
| Native.m | 404 | 72 | 51 | 0 | 35 | 246 | Mount, observers, extractor, view ownership |
| GoogleAccount.h | 316 | 72 | 105 | 64 | 12 | 63 | Keychain, requests, socket loop, sheets |
| Artwork.h | 53 | 6 | 16 | 0 | 5 | 26 | Download identity and image targets |
| BrowseController.h | 273 | 8 | 62 | 0 | 24 | 179 | Preferences, topic actions and tiles |
| Classic.h | 251 | 0 | 0 | 0 | 4 | 247 | Paint interpreter and custom controls |
| ClassicController.h | 105 | 0 | 61 | 0 | 16 | 28 | Snapshot handles and fetch replies |
| Guide.h | 59 | 0 | 0 | 0 | 5 | 54 | Board and cell paint |
| GuideController.h | 79 | 0 | 14 | 0 | 7 | 58 | Station bindings and guide views |
| VideoDetails.h | 183 | 6 | 42 | 0 | 17 | 118 | Comment requests and inspector |
| LiveController.h | 148 | 5 | 53 | 0 | 13 | 77 | Tuner commands and feed sheet |
| LiveTV.h | 99 | 1 | 7 | 1 | 5 | 85 | Shuffle binding, dial and animation |
| CaptionPiP.h | 152 | 133 | 0 | 0 | 4 | 15 | Sample delegate, compositing and glyph drawing |
| FloatingPlayer.h | 82 | 37 | 4 | 0 | 5 | 36 | Floating panel and controls |
| FramePool.h | 35 | 35 | 0 | 0 | 0 | 0 | CoreVideo pool and CoreMedia samples |
| Fullscreen.h | 98 | 40 | 11 | 0 | 5 | 42 | Event monitors and HUD |
| Language.h | 100 | 36 | 22 | 0 | 12 | 30 | AV track discovery and menus |
| MPV.h | 198 | 123 | 5 | 65 | 5 | 0 | Render callback, libmpv and sample delivery |
| Media.h | 33 | 7 | 17 | 0 | 9 | 0 | URL parsing and source projection |
| PiPGeometry.h | 15 | 0 | 0 | 0 | 15 | 0 | Geometry conversions |
| PictureInPicture.h | 313 | 198 | 44 | 0 | 27 | 44 | PiP delegates, state dispatch and mini UI |
| PlaybackController.h | 287 | 110 | 74 | 0 | 34 | 69 | Engine effects, decoder selection and controls |
| PlayerLayout.h | 77 | 12 | 0 | 0 | 9 | 56 | Layer placement and view frames |
| Subtitles.h | 106 | 9 | 30 | 0 | 12 | 55 | Track download, selection and overlay |
| Style.h | 132 | 0 | 0 | 0 | 10 | 122 | Fonts, tracking and painting |
| WindowControls.h | 87 | 0 | 0 | 0 | 3 | 84 | Widget construction and binding |
| Total | 3844 | 910 | 628 | 130 | 442 | 1734 | |

## Where ownership can actually change

1. **Move the extractor and result store first.** Native.m 41–83 launches the bundled helper, schedules termination, reads stdout and returns to the main thread. The portable client already uses channels, arguments and a process timeout in client.blood 45–59. Reuse the full request and result contracts from videos/catalog.blood and core/results.blood. Preserve bundled path lookup, cancellation, timeout, errors and stale token rejection. ClassicController.h 3–85 mirrors progress and retains groups by handle. Move the store and completion dispatch together. Blood already chooses page actions. Keep focus, scroll and image targets in the host. Portable library.blood demonstrates atomic JSON persistence, but migrating existing defaults requires an importer.
2. **Reduce crossings before translating controllers.** Core.h declares the ABI. Model.h 4–23 encodes JSON, retries with larger output and decodes again. Media.h 21–37 projects formats for Blood. Move projection and non-secret command orchestration into typed shared sessions. Preserve equivalent URL parsing and validation. Return compact view updates and effect requests. Keep raw native handles in the adapter. LiveController.h 46–105 and PlaybackController.h 165–226 mostly execute plans from bt_tuner and bt_engine. Recreating those decisions would duplicate existing work. Commit state before invoking reentrant effects as core/lifecycle.blood requires.
3. **Separate account services.** GoogleAccount.h 85–140 mixes socket operations, cancellation and callback parsing. Lines 176–244 execute Blood account plans and HTTP requests. Move field binding and response handling behind the existing core/account_flow.blood interface. Require tested loopback, redirect rejection, request deadlines and cancellation before switching. Keep secrets out of generic view snapshots. Use platform credential stores such as Keychain, Windows Credential Manager and Linux Secret Service, with explicit handling when unavailable. The portable favorites file is unsuitable for tokens.
4. **Keep media callbacks local.** MPV.h 14–25 hardcodes a Homebrew loader. Lines 81–106 mix ordinary mpv calls with display setup. Lines 107–189 couple software rendering to pixel pools, backpressure, clocks and synchronized shutdown. desktop/portable/player.blood demonstrates direct Blood FFI for basic mpv commands and properties with a separate video window. It does not prove safe render callbacks, embedded surfaces or AVKit handoff. Keep the high-frequency path and CaptionPiP.h 44–61 compositing together. PictureInPicture.h 196–230 depends on undocumented panel and layer class names. Isolate that workaround and test fallback when those names change. Lines 284–312 attach actual AVKit content sources.
5. **Prototype the renderer before committing to parity.** desktop/mac/main.blood owns the runner and pulse but leaves the draw closure empty. Native.m 213–349 installs AppKit views. Classic.h 22–132 interprets paint commands, Guide.h draws cells, Style.h handles tracking and PlayerLayout.h applies frames. Blood already supplies much of the layout and paint data. Prove one guide page with real artwork, text metrics, scrolling, keyboard focus, accessibility and resize performance in the portable UI. Then migrate details, live controls and overlays in stages. Retain a native surface where embedding requires one.

## Targets and proof

Holding the macOS total fixed at 11,621 lines, a one-for-one replacement requires 358 lines for 70%, 1,520 for 80% and 2,682 for 90%. Moving all 628 shared lines that way yields 72.3%. Even moving shared work plus all 130 C lines and deleting all 442 bridge lines yields only 76.3% before removing corresponding Blood wrappers. At 90% the fixed-size budget is 1,162 native lines, leaving 252 beyond the central Apple estimate. A smaller codebase makes that budget tighter. Recount both sides after each milestone. Avoid padding source or excluding generated bindings to claim progress.

Use one shared application session and one portable view implementation with capability-specific media and credential adapters. Keep macOS AVKit as an enhanced backend. For Windows and Linux first ship and test the separate mpv window, then evaluate embedding per window system, including Wayland. Advertise floating playback separately from system PiP. Package compatible libmpv and bdlp binaries or verify prerequisites on clean machines. Test helper discovery, actual video and audio, seek, captions, quality changes, focus, suspend, shutdown and stale replies on each OS. Run macOS PiP, caption, resize and handoff regressions alongside these checks.

This was a static source audit. desktop/build.py selects different entry points and its cross-check emits IR. That step alone cannot verify linking, packaging or playback. I did not launch applications or test OS behavior.
