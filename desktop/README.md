# BloodTube Desktop

The default macOS build opens a single Blood UI window with the Classic browser, embedded video and system Picture in Picture. Its application ID is `local.bloodtube.desktop`. Favorites, history, onboarding and preferences are separate from Classic. The app leaves Google sign-in disabled by default.

## Build the Mac app

Use Blood 0.0.25, Python 3, Xcode, Apple silicon Homebrew libmpv and internet access at first launch. See the [project setup](../README.md#build). From the repository root run

```sh
python3 desktop/build.py
open out/desktop/BloodTube.app
```

The first build fetches the dependencies pinned in [package.lock](package.lock) and validates the lock before running frozen checks. The build also writes an ad-hoc signed archive to `out/desktop/BloodTube.zip`. The archive includes a private copy of libmpv with its linked dependencies. The build checks the strict signature before copying to the workspace because cloud storage can attach Finder metadata.

## How it works

- [The Mac entry point](mac/main.blood) creates the window with Blood's ui.app runner. Blood owns the event loop and media timer. The window starts hidden so the host can configure it before presentation.
- [The browser model](../core/browser.blood) supplies the tabs, topic catalog, station presets, navigation decisions, favorites and history policy, and media presentation choices. [Control rules](../core/controls.blood) and [transport layout](../core/layout.blood) are shared with Classic.
- [Feeds](../core/feeds.blood), [stream selection](../core/media.blood), [playback transitions](../core/playback.blood), [caption decoding](../core/captions.blood) and [control drawing plans](../core/chrome.blood) run in Blood. The adapter passes value data and draws the resulting plans.
- [The Mac integration](../videos/Native.m) mounts the existing AppKit view hierarchy into the Blood window, keeps its original delegates and observes lifecycle notifications. The integration still contains substantial Objective-C view and controller code. The Mac application runs in one process and uses bdlp as its extractor.
- [Embedded playback](../videos/playback/PlaybackController.h) uses AVPlayer and libmpv. [Picture in Picture](../videos/playback/PictureInPicture.h) uses AVKit's player layer or sample buffer source with the subtitle bridge and source-sized frames. View → Use System Picture in Picture selects the system path, enabled by default for Desktop. During system PiP, both sample buffer paths fit the video and subtitles to the panel without encoding any black border. Turning it off selects the resizable floating player.

## Portable client

Linux and Windows still use the [standalone Blood UI](portable/client.blood) and libmpv output window. On macOS this client is available explicitly with `python3 desktop/build.py --portable`. It does not have the Mac browser, embedded video or AVKit PiP. It uses a separate favorites file under .bloodtube in LOCALAPPDATA, XDG_DATA_HOME or HOME.

Float video requests a borderless, always-on-top native libmpv window sized to fit 416 × 260, preserving aspect ratio across quality changes. Restore window reapplies the earlier scale, border and fullscreen state. Stacking depends on the window manager. This path does not use Windows Compact Overlay.

Use the [native UI toolchain](https://github.com/anomalyco/blood/blob/427981f4d5a53da52eaa1f70b75170bd23c2de46/pkg/ui/README.md), libmpv and a matching platform build of bdlp on PATH. Linux requires the Blood UI Wayland or X11 and Vulkan dependencies. Windows needs the experimental Win32 and Direct3D toolchain and mpv import library and DLL. Use `python3 desktop/build.py` on Linux or `py -3 desktop/build.py` on Windows. The outputs are `out/desktop/BloodTube` and `out/desktop/BloodTube.exe` respectively.

## Verification

Run `python3 desktop/build.py --live --cross-check` for model, headless search and playback tests and Linux and Windows compiler IR. IR generation does not link native libraries or exercise the destination window managers.

Run `BT_EVAL_SPACE=<inactive-ID> ./eval/verify.sh desktop` with the placeholder replaced by an inactive managed Space ID for the Mac client. See [the regression guide](../eval/README.md) for the separate visual comparison and system PiP checks.


## Release packages

The [Actions workflow](../.github/workflows/checks.yml) builds release candidates on pushes, pull requests and manual runs. Download the matching package artifact, then extract the archive inside it. Keep the extracted directory together.

| Package | Start | Host requirements |
| --- | --- | --- |
| BloodTube-macos-arm64.zip | Open BloodTube.app | Apple silicon, macOS 15 or later |
| BloodTube-windows-x64.zip | BloodTube/BloodTube.exe | x64 Windows with system curl and Direct3D 12 |
| BloodTube-linux-x64.tar.gz | Run BloodTube/BloodTube | Ubuntu 24.04 x64 or compatible glibc, desktop fonts, display server and Vulkan driver |

All three packages include the playback library. On first launch BloodTube downloads [bdlp v0.4.0](https://github.com/extoci/bdlp/releases/tag/v0.4.0) directly from its publisher over HTTPS. The launcher checks SHA-256 before installation and on each startup. Restart with network access to retry a failed installation. The executable lives under `~/Library/Application Support/BloodTube/v0.4.0` on Mac, `%LOCALAPPDATA%/BloodTube/v0.4.0` on Windows or `$XDG_DATA_HOME/bloodtube/v0.4.0` on Linux (default data directory `~/.local/share`).

Linux also ships curl and the linked graphics and media libraries. The Linux launcher sets library and helper paths for the application process. No Blood installation is required. Source builds still need the toolchains above. To package locally use `python3 desktop/build.py --package` in a matching build environment. Windows needs `BT_MPV_DLL` set to the DLL associated with the import library.

The clean install jobs use new hosted runners. Linux runs inside a fresh Ubuntu container with Xvfb and software Vulkan. Tests check first launch, cache reuse, repair of a corrupted helper, a local video through the bundled decoder and a visible application window. They do not verify live YouTube access, hardware acceleration, physical audio output or OS download warnings.

The source-only tag `v0.1.0` skips package automation. Pushing another version tag such as `v1.0.0` runs the same checks and then publishes the exact archives with SHA256SUMS to GitHub Releases. Ordinary commits do not create releases. The macOS app is ad-hoc signed, without Apple notarization. Windows binaries have no project signing certificate. Review upstream redistribution terms, including bdlp and the linked media libraries, before external distribution.
