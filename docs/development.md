# Developing BloodTube

## Repository map

| Directory | Contents |
| --- | --- |
| [core](../core/) | Shared Blood rules, models and unit tests |
| [desktop](../desktop/) | Build driver, locked dependencies, macOS entry point and portable Blood client |
| [videos](../videos/) | Blood bridge and Mac implementation split into browser, playback, live TV, account and UI |
| [tests](../tests/) | Offline macOS fixtures, repository checks and regression checker tests |
| [eval](../eval/) | Live playback, performance budgets, visual comparison and isolated Mac runner |
| [scripts](../scripts/) | Compiler installer, pinned media helper and source line counts |
| [docs](../docs/) | Architecture and optional account setup |
| [design](../design/) | Classic screenshots used in this README |
| [legacy](../legacy/) | Separate Music prototype and unused DVD views |

## Tests and code share

After setup, run `make test` for the offline suite. Run `make build` for the desktop tests and application build. GitHub Actions runs native builds on macOS, Windows and Linux on pushes and pull requests. Windows and Linux also launch the portable client and check for a visible window. The offline player test decodes a locally generated clip with output disabled. Live YouTube access is separate. [Test coverage and commands](../tests/README.md) explain which checks require macOS or a live session.

Run `make stats` for Blood and Objective-C/C source line counts. The macOS figure includes shared code, the Blood window entry point and the Mac bridge. The combined figure adds the portable client once. Both exclude comments on their own lines, blanks, manifests, tests, tooling, dependencies and legacy code. Headers count because they implement much of the app.

## Regression checks

For the migration gate, set `BT_EVAL_SPACE` to an inactive managed desktop ID and run `BT_CLASSIC_PNG=1 make parity` to compare against the frozen Classic PNG hashes. Checkouts containing Classic commit `06dbb5d` can also run `make parity` to render both versions. This runs offline tests, builds one Desktop eval app, compares nine screens with Classic, runs all 16 live scenarios and prints the source mix. A failed step stops the gate. Fix the cause before starting a fresh run.

Run `make regression` with `BT_EVAL_SPACE` set to an inactive managed desktop ID for the full Desktop regression suite. The [evaluation guide](../eval/README.md) explains how to build the separate muted playback runner, check performance budgets and exercise Live TV, fullscreen, subtitles and PiP. The normal app does not include the runner.

## Components and limits

- [Portable Blood core](../core/rules.blood) handles Featured ordering, station rotations, subtitle timing, playback eligibility, high-resolution routing, queue boundaries, ID validation and stream ranking. See [migration notes](../docs/blood-first.md) for the platform plan.
- [main.blood](../videos/main.blood) starts the macOS client and exposes the core through [Core.h](../videos/Core.h).
- [Native.m](../videos/Native.m) starts the AppKit app, sets up menus and builds the window. Tube's methods are grouped by responsibility and included in one Objective-C translation unit.
- [BrowseController.h](../videos/browser/BrowseController.h) handles search, topics, lists and local storage. [LiveController.h](../videos/live/LiveController.h) handles station selection and playback rotation.
- [PlaybackController.h](../videos/playback/PlaybackController.h) selects streams, handles playback events and coordinates the AVPlayer and libmpv engines. [PlayerLayout.h](../videos/playback/PlayerLayout.h) sizes the video and controls.
- [PictureInPicture.h](../videos/playback/PictureInPicture.h) manages transitions between the main window, floating playback and browsing. [FloatingPlayer.h](../videos/playback/FloatingPlayer.h) owns the resizable panel.
- bdlp runs as a separate Blood executable with its upstream QuickJS engine and system curl. The helper is preserved byte for byte in Resources because it carries an appended engine. The app uses no yt-dlp or Python. The build is ad-hoc signed for local development. Upstream helper redistribution rights and distribution signing remain unresolved.
- Playback uses an HLS master with audio when available, then a combined H.264/AAC MP4. High resolutions can also use separate DASH tracks through videos/playback/MPV.h. Authenticated playback is unsupported. Availability and quality depend on YouTube. Search and playback send requests to YouTube and its media hosts. The app ignores bdlp user config.
- The earlier Music prototype remains separate. Only the music build uses legacy/music/Mac.m and WebKit.
