# BloodTube migration results and cross-platform priorities

The [independent file audit](independent-native-audit.md) estimates what can move. This companion measures what actually changed between `43225d5` and `9789582` on `feature/blood-first`.

## Why only 95 native lines disappeared

I read both Git trees using the filters in [code_share.py](../scripts/code_share.py). Across the 27 current files, twelve shrank by 459 counted lines in total. Fifteen grew or appeared, adding 364. These are per-file net changes, so a move between files can contribute on both sides.

| Native scope under videos | Before | After | Change |
|---|---:|---:|---:|
| Root host and ABI | 612 | 563 | −49 |
| Browser | 1,123 | 1,003 | −120 |
| Playback | 1,551 | 1,496 | −55 |
| Live TV | 257 | 247 | −10 |
| Account | 293 | 316 | +23 |
| UI | 103 | 219 | +116 |
| **Total** | **3,939** | **3,844** | **−95** |

The largest reductions were BrowseController.h (101), Native.m (88), GuideController.h (82) and PlaybackController.h (66). The new WindowControls.h, Artwork.h and FramePool.h contain 87, 53 and 35 lines respectively. Classic.h grew by 41 lines. New files include code split out of earlier files.

Mac Blood grew by 4,701 lines, from 3,076 to 7,777. The shared core grew by 4,410, the videos package by 291 and the Mac entry point stayed at 46. This explains the rise from 43.85% to 66.92% despite only a 2.41% native reduction.

## What runs on each OS

[The build](../desktop/build.py) stages portable helpers for tests, then chooses a single entry point. [The Mac runner](../desktop/mac/main.blood) leaves its draw closure empty and mounts the AppKit hierarchy. [The portable UI](../desktop/portable/client.blood) builds a separate widget tree with its own state, actions and search worker. Its [player](../desktop/portable/player.blood) controls a separate mpv window and implements floating by changing window properties. Its [station](../desktop/portable/station.blood) maintains a separate queue.

The entire desktop/portable tree is unchanged across the two commits. Its production files reference seven distinct tubecore names directly — video_id, rotation, station_failures, resource_url, toggle, PlaybackContext and can_play. Direct references show which interfaces the portable client calls. They do not measure transitive execution. The 68.13% all-client inventory includes code that only one client uses.

## Target budgets

Track the macOS percentage and absolute native count together. These are planning scenarios based on the measured 11,621-line Mac scope. The one-for-one column assumes one new Blood line per native line removed. The deletion column assumes existing Blood already performs the work and there is no new Blood code.

| Target | One-for-one replacements | Native lines left | Deletions only |
|---|---:|---:|---:|
| 70% | 358 | 3,486 | 511 |
| 75% | 939 | 2,905 | 1,252 |
| 80% | 1,520 | 2,324 | 1,900 |
| 85% | 2,101 | 1,743 | 2,472 |
| 90% | 2,682 | 1,162 | 2,980 |

## Recommended sequence

1. **Target 70% with a shared search and playback session.** Have both entries call the same Blood code for request generation, result parsing, stale reply rejection, current selection and queue updates. Reuse the portable worker's channel pattern with the Mac extractor's timeout, cancellation, error and bundled path behavior. Move result storage and its consumers together to eliminate duplicate dictionaries. Verify search → play → browse → search → next, including a late reply and closing mid-request, through both entries.
2. **Target 80% by sharing view construction.** Prototype Guide and one shelf before replacing other AppKit controls. Share layout, artwork placement, input events, focus and accessibility. Keep native text and video surfaces where required. The [existing evaluation host](../eval/macos/Player.m) subclasses Tube and [navigation checks](../eval/macos/Navigation.h) inspect actual native objects. Preserve those observation points and the same shipping code path. A separate Classic implementation used only for tests would invalidate the comparison.
3. **Treat 90% as conditional.** At fixed size the native allowance is 1,162 lines. The independent estimate of 910 Apple-specific lines leaves about 252 for all remaining bindings and rendering. Validate a shared renderer and embedded playback first. Keep native PiP and caption handoff in the Apple adapter. The [current workaround](../videos/playback/PictureInPicture.h) identifies private panel and layer names, so verify resizing and fallback on each supported macOS release.

Keep the existing muted macOS parity gate, its [Classic reference](../eval/visual.py) and thresholds unchanged. Require real Windows and Linux builds, packaging and playback runs as separate evidence. The existing cross-check emits compiler IR only. Exercise embedded playback, 4K, audio selection, subtitles, seek, resume, fullscreen and background restrictions. Verify platform PiP separately from a borderless floating window and record whether each environment supports it.
