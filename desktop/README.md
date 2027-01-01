# BloodTube Desktop

The default macOS build opens a single Blood UI window with the Classic browser, embedded video and system Picture in Picture. Its application ID is `local.bloodtube.desktop`. Favorites, history, onboarding and preferences are separate from Classic. The app leaves Google sign-in disabled by default.

## Build the Mac app

Use Blood 0.0.25, Python 3, Xcode, Apple silicon Homebrew libmpv and internet access at first launch. See the [project setup](../README.md#build). From the repository root run

```sh
python3 desktop/build.py
open out/desktop/BloodTube.app
```

The first build fetches the dependencies pinned in [package.lock](package.lock) and validates the lock before running frozen checks. The build also writes an ad-hoc signed archive to `out/desktop/BloodTube.zip`. Homebrew libmpv is used at link time. The launcher obtains the runtime separately. The build checks the strict signature before copying to the workspace because cloud storage can attach Finder metadata.

## How it works

- [The Mac entry point](mac/main.blood) creates the window with Blood's ui.app runner. Blood owns the event loop and media timer. The window starts hidden so the host can configure it before presentation.
- [The browser model](../core/browser.blood) supplies the tabs, topic catalog, station presets, navigation decisions, favorites and history policy, and media presentation choices. [Control rules](../core/controls.blood) and [transport layout](../core/layout.blood) are shared with Classic.
- [Feeds](../core/feeds.blood), [stream selection](../core/media.blood), [playback transitions](../core/playback.blood), [caption decoding](../core/captions.blood) and [control drawing plans](../core/chrome.blood) run in Blood. The adapter passes value data and draws the resulting plans.
- [The Mac integration](../videos/Native.m) mounts the existing AppKit view hierarchy into the Blood window, keeps its original delegates and observes lifecycle notifications. The integration still contains substantial Objective-C view and controller code. The Mac application runs in one process and uses bdlp as its extractor.
- [Embedded playback](../videos/playback/PlaybackController.h) uses AVPlayer and libmpv. [Picture in Picture](../videos/playback/PictureInPicture.h) uses AVKit's player layer or sample buffer source with the subtitle bridge and source-sized frames. View → Use System Picture in Picture selects the system path, enabled by default for Desktop. During system PiP, both sample buffer paths fit the video and subtitles to the panel without encoding any black border. Turning it off selects the resizable floating player.

## Portable client

Windows and Linux share the [Blood browser](portable/client.blood), Classic-style navigation, thumbnail rows, program guide and TV controls. The [player](portable/screen.blood) displays frames from libmpv’s software render API in the Blood window. A [small C adapter](portable/frame.c) binds the render parameters. If the renderer cannot initialize, libmpv can still supply a standalone video window. The optional portable Mac build is for development. Packaged Windows and Linux launchers supply their platform thumbnail decoders.

Browse and PiP switch the same playback session to an always-on-top libmpv window. Full screen uses the native mpv video output. The window manager controls stacking and resizing. This is a floating window on Windows and Linux, without Windows Compact Overlay or AVKit system integration. Quality and subtitle availability depend on the source. The portable language menus offer additional direct audio and WebVTT tracks and a fallback to cycling the tracks already loaded by mpv. The Mac player has separate decoder and caption paths.

Use the [native UI toolchain](https://github.com/anomalyco/blood/blob/427981f4d5a53da52eaa1f70b75170bd23c2de46/pkg/ui/README.md), libmpv and a matching platform build of bdlp on PATH. Linux requires the Blood UI Wayland or X11 and Vulkan dependencies. Windows needs the experimental Win32 and Direct3D toolchain and mpv import library and DLL. Use `python3 desktop/build.py` on Linux or `py -3 desktop/build.py` on Windows. The outputs are `out/desktop/BloodTube` and `out/desktop/BloodTube.exe` respectively.

## Verification

Run `python3 desktop/build.py --live --cross-check` for model, headless search and playback tests and Linux and Windows compiler IR. IR generation does not link native libraries or exercise the destination window managers.

Run `BT_EVAL_SPACE=<inactive-ID> ./eval/verify.sh desktop` with the placeholder replaced by an inactive managed Space ID for the Mac client. See [the regression guide](../eval/README.md) for the separate visual comparison and system PiP checks.


## Release packages

The [workflow](../.github/workflows/checks.yml) builds packages on native runners. Use `python3 desktop/build.py` for Mac or `python3 desktop/build.py --package` on Windows or Ubuntu with the [CI build dependencies](../scripts/ci). The launcher and its client must stay together. No Blood installation is needed to run a package.

All three launchers obtain [bdlp v0.4.0](https://github.com/extoci/bdlp/releases/tag/v0.4.0) directly from GitHub. They check the SHA-256 digest before use and replace a damaged cache on restart. During downloads, the native setup window shows the current component, bytes transferred and percentage. Verification and installation use a moving indicator. Choose **Cancel** to stop setup or **Retry** after fixing a network or storage problem. Retry checks the cache and reuses completed components. A verified cache skips the setup window on subsequent launches.

Setup runs before the Blood UI and media libraries are available. The [AppKit launcher](bootstrap/Launcher.m), [Windows Forms launcher](bootstrap/Launcher.cs) and [GTK launcher](bootstrap/setup.py) use the platform controls with a shared visual layout. The Ubuntu package installs GTK 3 and its Python bindings through APT. The [Unix download script](bootstrap/download.sh) reports progress only to setup. Normal extraction requests still return just the helper path.

| Package | Playback and graphics | Per-user storage |
| --- | --- | --- |
| Apple silicon ZIP | Downloads the [IINA v1.5.2 disk image](https://github.com/iina/iina/releases/tag/v1.5.2), verifies its digest, mounts it read-only, copies the player libraries and discards the image. IINA itself is never launched. | `~/Library/Application Support/BloodTube/` |
| Windows x64 ZIP | Windows tar extracts only the player DLL from the verified [mpv development archive](https://github.com/shinchiro/mpv-winbuild-cmake/releases/tag/20261210). | `%LOCALAPPDATA%/BloodTube/v0.4.0/` |
| Ubuntu 24.04 amd64 DEB | APT installs [libmpv2](https://packages.ubuntu.com/noble/libmpv2) and its dependencies. First launch verifies and extracts [wgpu-native](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1). | `$XDG_DATA_HOME/bloodtube/` or `~/.local/share/bloodtube/` |

### Portable startup troubleshooting

On Windows, extract the entire ZIP and run `BloodTube.exe`. Leave `BloodTubeClient.exe` alongside it. The launcher sets the player library path for the client. If the client exits before its window opens, the launcher retries once using software rendering. If that fails, record the hexadecimal exit code from the error dialog. To test software rendering directly, open PowerShell in the extracted folder and run `$env:BLOOD_UI_FORCE_WARP="1"; .\BloodTube.exe` in a fresh session.

On Ubuntu, run `bloodtube` from a terminal to see graphics driver errors. Include the distribution, the output of `echo "$XDG_SESSION_TYPE"` and whether the problem occurs during setup, topic selection or browsing in a report.

Both clients initialize playback on demand so the browser can open before the first video is played.

### Package verification

The [bootstrap code](bootstrap) pins downloads and verifies cached files. The [clean install checks](../scripts/ci/verify_package.py) inspect package contents and notices, start the app, test local decoding, reopen with cached files and repair a corrupted extractor. Windows and Ubuntu CI also exercise Retry, select a topic and check the saved selection. They do not cover live streaming, physical audio output, hardware acceleration or OS warnings.

Version tags other than the source-only v0.1.0 trigger release packaging after those checks pass. GitHub provides source for the tagged client and build scripts. Blood-source.tar.gz contains the matching compiler, runtime, standard library and UI source. The release also provides SHA256SUMS.
