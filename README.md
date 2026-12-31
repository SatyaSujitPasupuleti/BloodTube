# BloodTube

See [release packages](desktop/README.md#release-packages) for installation, platform requirements and clean-machine checks.

[BloodTube Desktop](desktop/README.md) builds the Blood-owned Mac window with Classic views, embedded playback and system PiP. Build it with `python3 desktop/build.py` after the [setup steps](#build). The Windows and Linux targets use the standalone player. See the [migration notes](docs/blood-first.md) for platform coverage.

## Repository map

| Directory | Contents |
| --- | --- |
| [core](core/) | Shared Blood rules, models and unit tests |
| [desktop](desktop/) | Build driver, locked dependencies, macOS entry point and portable Blood client |
| [videos](videos/) | Blood bridge and Mac implementation split into browser, playback, live TV, account and UI |
| [tests](tests/) | Offline macOS fixtures, repository checks and regression checker tests |
| [eval](eval/) | Live playback, performance budgets, visual comparison and isolated Mac runner |
| [scripts](scripts/) | Compiler installer, pinned media helper and source line counts |
| [docs](docs/) | Architecture and optional account setup |
| [design](design/) | Classic screenshots used in this README |
| [legacy](legacy/) | Separate Music prototype and unused DVD views |

## Classic for macOS

A native macOS video client for Apple silicon. The list, blue navigation bar and black tab strip take inspiration from the [original iOS YouTube app](https://www.macworld.com/article/218741/apple_will_not_include_youtube_app_in_ios_6.html). The standalone Classic target (`./build.sh videos`) builds in `out/blood-first` with separate preferences and its own Google Keychain entry. The DVD version remains on `feature/dvd-library`.

![Featured videos](design/classic/featured.png)

Choose up to six **Topics** to customize Featured. BloodTube uses these as public YouTube search queries. For You interleaves results, followed by a section for each topic. Click a row to play. Click the creator name or blue arrow to see uploads. Use Back (⌘[) to restore your previous list and scroll position. Press ⌘L to search or paste a link.

The star toggles Favorites. Subscribe on a creator page to add a channel to local Subscriptions. History holds the last 100 distinct videos on this Mac. Guide (⌘G) opens the channel grid.

## Live TV

![Live TV tuner](design/classic/live.png)

On your first visit to **Live TV**, choose feeds while the first channel starts playing. Select **Use Defaults** to keep the presets. **＋ Add Feed** appends a topic and tunes to it immediately. Move the pointer over the screen to reveal playback controls. They fade after 2.5 seconds and stay visible while paused. The six presets are Animation, Nature, Space, Gaming, Travel and Science. Use **CH − / CH +** or the arrow keys (↓ / ↑) to surf, or choose a station directly from **List**. **Edit** saves your own comma-separated topics independently of Featured. Clear the field and save to restore the presets.

Each station shuffles up to 24 public YouTube results and reshuffles after a full cycle. BloodTube caches lineups for the session. Switching tabs stops playback. PiP takes just the current video with you.

[LoopTV](https://github.com/Significant-Hobbies/looptv) inspired the topic channels and [ErsatzTV](https://ersatztv.org/docs/scheduling/classic/items/) inspired the shuffle order.

## Subtitles

Use the captions bubble beside PiP to choose a track or turn subtitles off. Automatic captions appear in a separate submenu. BloodTube remembers the selected track when subsequent videos offer it. Captions follow the playback clock in the main player, Live TV and full screen. Select subtitles before entering PiP to carry them into the native floating player. The resizable floating player lays out subtitles with the video as you drag the window edges.

## Audio

Use **Audio** beside Channel & Comments to choose an alternate soundtrack when a stream provides one. The choice applies to the current video and carries over to compatible quality settings. Different streams can offer different languages. Changing audio on a direct 1440p or 2160p stream may briefly rebuffer. This control has no effect on the interface or search language.

## Channel and comments

While playing a video, click **Channel & Comments** to open a side panel. About shows available channel and video metadata. **Comments** requests up to 20 top-level public comments through the bundled helper. Reading comments does not require sign-in. Use **View channel** to browse uploads with the current video in PiP. Close the panel to restore the full video area. Changing videos dismisses the panel.

## Now Playing

Use the black transport bar to go to the previous or next video, pause, mute, seek, open PiP or enter fullscreen. The blue header has Browse, Favorite, background playback and quality. The white area below the transport shows the current resolution, creator, audio and comments.

## Fullscreen playback

Use Full Screen, press F, or double-click the video. The video fits the window without cropping. Black bars can remain when the display and video have different proportions. Controls hide after 2.5 seconds of inactivity while playing, even if the pointer rests on a button. Moving the pointer brings them back. Space toggles playback. Pausing, scrubbing or opening the inspector keeps controls visible. Escape exits fullscreen first, then returns to browsing if pressed again. Entering fullscreen closes the channel inspector so the video has the entire window.

## Picture in Picture and background playback

Choose Browse, press Escape, or use ⌘L while watching to float the current video and keep browsing. The PiP button also returns you to browsing. The optional AppKit panel keeps the video aspect ratio, remembers your width and places playback controls in the title bar. Return restores the player and closing the window stops playback. Starting another video replaces the first.

**View → Use System Picture in Picture** switches subsequent sessions to Apple's AVKit PiP. Desktop enables it by default. Video fits the system panel without added borders. Classic defaults to the AppKit panel.

By default switching apps, hiding BloodTube or minimizing the player pauses playback. Press Play to continue when you return. Check Allow background playback to keep the current video running without a floating window. This resets when opening another video. Closing the main window stops playback.

## Quality

The shared playback bar offers Play or Pause, Mute, seeking, elapsed time, PiP and Full Screen at every quality. Choose **1440p** or **2160p** for full resolution when a video offers direct VP9 video and AAC audio. BloodTube remembers the selection. Check the height under the title to confirm actual playback. The player uses libmpv with VideoToolbox and feeds frames to an Apple sample buffer layer for native Picture in Picture. Switching streams can briefly rebuffer.

Auto uses AVPlayer. HLS choices are upper limits and can exceed what AVPlayer actually plays. Source means a single combined MP4. Desktop release packages include libmpv. The standalone Classic target uses Homebrew for high-resolution playback. See the [Chrome comparison and regression eval](eval/README.md).

## Google account

Google sign-in is hidden by default. For a single developer session launch the executable with `-EnableGoogleSignIn YES`. Then choose Account to configure a Google Cloud desktop OAuth client. See [Google setup](docs/google.md) for client registration, sign-in, optional read-only subscriptions and sign-out. Playback always uses public streams.

## Build

The local build uses Blood 0.0.25 and Apple command line tools. For a fresh checkout, install the compiler with the included upstream installer and fetch the pinned Apple Silicon [bdlp release](https://github.com/extoci/bdlp/releases/tag/v0.4.0).

```sh
brew install mpv
sh scripts/install-blood.sh --version 0.0.25 --root "$PWD/.blood"
./scripts/setup-helper.sh
python3 desktop/build.py
open out/desktop/BloodTube.app
```

Quit any earlier BloodTube process before launching the new build.

## Tests and code share

After setup, run `make test` for the offline suite. Run `make build` for the desktop tests and application build. GitHub Actions runs native builds on macOS, Windows and Linux on pushes and pull requests. Windows and Linux also launch the portable client and check for a visible window. The offline player test decodes a locally generated clip with output disabled. Live YouTube access is separate. [Test coverage and commands](tests/README.md) explain which checks require macOS or a live session.

Run `make stats` for Blood and Objective-C/C source line counts. The macOS figure includes shared code, the Blood window entry point and the Mac bridge. The combined figure adds the portable client once. Both exclude comments on their own lines, blanks, manifests, tests, tooling, dependencies and legacy code. Headers count because they implement much of the app.

## Regression checks

For the migration gate, set `BT_EVAL_SPACE` to an inactive managed desktop ID and run `BT_CLASSIC_PNG=1 make parity` to compare against the frozen Classic PNG hashes. Checkouts containing Classic commit `06dbb5d` can also run `make parity` to render both versions. This runs offline tests, builds one Desktop eval app, compares nine screens with Classic, runs all 16 live scenarios and prints the source mix. A failed step stops the gate. Fix the cause before starting a fresh run.

Run `make regression` with `BT_EVAL_SPACE` set to an inactive managed desktop ID for the full Desktop regression suite. The [evaluation guide](eval/README.md) explains how to build the separate muted playback runner, check performance budgets and exercise Live TV, fullscreen, subtitles and PiP. The normal app does not include the runner.

## Components and limits

- [Portable Blood core](core/rules.blood) handles Featured ordering, station rotations, subtitle timing, playback eligibility, high-resolution routing, queue boundaries, ID validation and stream ranking. See [migration notes](docs/blood-first.md) for the platform plan.
- [main.blood](videos/main.blood) starts the macOS client and exposes the core through [Core.h](videos/Core.h).
- [Native.m](videos/Native.m) starts the AppKit app, sets up menus and builds the window. Tube's methods are grouped by responsibility and included in one Objective-C translation unit.
- [BrowseController.h](videos/browser/BrowseController.h) handles search, topics, lists and local storage. [LiveController.h](videos/live/LiveController.h) handles station selection and playback rotation.
- [PlaybackController.h](videos/playback/PlaybackController.h) selects streams, handles playback events and coordinates the AVPlayer and libmpv engines. [PlayerLayout.h](videos/playback/PlayerLayout.h) sizes the video and controls.
- [PictureInPicture.h](videos/playback/PictureInPicture.h) manages transitions between the main window, floating playback and browsing. [FloatingPlayer.h](videos/playback/FloatingPlayer.h) owns the resizable panel.
- bdlp runs as a separate Blood executable with its upstream QuickJS engine and system curl. The helper is preserved byte for byte in Resources because it carries an appended engine. The app uses no yt-dlp or Python. The build is ad-hoc signed for local development. Upstream helper redistribution rights and distribution signing remain unresolved.
- Playback uses an HLS master with audio when available, then a combined H.264/AAC MP4. High resolutions can also use separate DASH tracks through videos/playback/MPV.h. Authenticated playback is unsupported. Availability and quality depend on YouTube. Search and playback send requests to YouTube and its media hosts. The app ignores bdlp user config.
- The earlier Music prototype remains separate. Only the music build uses legacy/music/Mac.m and WebKit.
