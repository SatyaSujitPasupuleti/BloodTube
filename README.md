# BloodTube

**Turn your favorite YouTube topics into TV channels.** Pick a subject, press play, and let BloodTube choose what comes next. Or search for a specific video and keep it playing in a floating window while you browse.

[Get BloodTube](#get-bloodtube) · [See performance](#how-it-runs) · [Mac user guide](docs/mac-guide.md)

![BloodTube Live TV on macOS, with a playing video, channel dial and Add Feed button](design/classic/live.png)

## Make a channel in seconds

Open **Live TV** and try Animation, Nature, Space, Gaming, Travel or Science. Want something more specific? Choose **Add Feed**, type *Japanese train journeys* or *backyard astronomy*, and tune in.

Each channel shuffles up to 24 public YouTube videos and plays them in sequence. Change channels whenever you like. You get the feeling of channel surfing with a lineup you choose.

## Open YouTube to something you picked

Choose up to six topics for **Featured**. Mix cooking tutorials with physics explainers, follow a creator, or star a video for later. Favorites, subscriptions and viewing history stay on your computer. You can start watching public videos without a Google account.

![Featured on macOS, with cooking, science and woodworking videos in one list](design/classic/featured.png)

## Keep watching while you look around

On Mac, click **Browse** during playback. The video moves into native Picture in Picture while you search or open a channel. Select captions first and they come along. If you switch apps without floating the video, playback pauses by default.

Pick a quality up to **4K** when the video offers it. The resolution under the title shows what you're actually watching. Open **Channel & Comments** for the description, public comments and more from the creator.

![Big Buck Bunny playing at 2160p in BloodTube on macOS, with quality, caption and PiP controls](design/classic/now-playing.png)

*Screenshots show the Mac interface. Some show the optional Account button, which is hidden by default. Video shown in the player is [Big Buck Bunny](https://www.youtube.com/watch?v=aqz-KE-bpKQ) by the Blender Foundation.*

## Get BloodTube

[**Download BloodTube v0.1.1**](https://github.com/SatyaSujitPasupuleti/BloodTube/releases/tag/v0.1.1) · [Build from source](#build)

| Your computer | How to start |
| --- | --- |
| Apple silicon Mac, macOS 15+ | Unzip `BloodTube-macos-arm64.zip`, move BloodTube to Applications and open it. |
| Windows 11 x64, Direct3D 12 | Extract `BloodTube-windows-x64.zip`. Open `BloodTube.exe` and keep the folder together. |
| Ubuntu 24.04 x64, Vulkan | In your download folder run `sudo apt install ./BloodTube-linux-x64.deb`, then run `bloodtube`. |

**Stay online for the first launch.** The app verifies and saves its video tools from GitHub. In v0.1.1 the first window can take a few minutes to appear. New source builds show [setup progress and a Retry button](desktop/README.md#release-packages) during installation. Ubuntu installs the player through APT. [What gets downloaded](desktop/README.md#release-packages)

The Mac app is ad-hoc signed and has no Apple notarization. The Windows app is unsigned. Your system may warn you or block launch.

**Windows and Linux** use a separate video window. Choose **Float video** to keep it on top, then **Restore window** to bring it back. Embedded playback and system Picture in Picture are Mac features. [Platform details](desktop/README.md#release-packages)

## How it runs

In three short tests on an **Apple M1 Pro**, 1080p playback used **130–168 MiB** of memory. At 4K, the player submitted **60 frames per second** in all three runs. These are measurements from one Mac, not minimum system requirements.

| Activity | CPU, one core = 100% | Memory, median RSS | Frames submitted/sec |
| --- | ---: | ---: | ---: |
| Browse | 0.9–1.4% | 89–133 MiB | — |
| 360p | 3.5–6.1% | 129–138 MiB | — |
| 720p | 3.9–7.3% | 131–144 MiB | — |
| 1080p | 4.9–7.7% | 130–168 MiB | — |
| 1440p | 17.7–33.0% | 280–348 MiB | 59.9–60.0 |
| 2160p (4K) | 21.2–40.2% | 444–621 MiB | 60.0 |
| 4K Picture in Picture while browsing | 29.0–34.1% | 463–633 MiB | 60.0 |

<details>
<summary>How we measured it and what passed</summary>

These ranges cover three pre-release runs of the Mac desktop client on macOS 27.0.1. The [benchmark](eval/README.md) played the same public Big Buck Bunny video, muted, on an inactive desktop. Each sample covered about ten seconds after warm-up. CPU and memory include helper processes. Shared memory may be counted twice. The dash marks cases where the player didn't report frame submissions. Submitted frames don't measure physical display refresh.

One uninterrupted run passed all 16 live scenarios and matched all nine Classic screenshots. Two runs exceeded the high-resolution CPU budget, and one of those also exceeded the 4K memory budget. Results vary with system load and stream availability.

Separately, [fresh-runner checks](https://github.com/SatyaSujitPasupuleti/BloodTube/actions/runs/52892328626) verified that all three packages opened a window and decoded a local video. Those checks don't measure live streaming performance on Windows or Linux.

</details>

## Before you watch

BloodTube is an independent desktop client for public YouTube videos. It isn't affiliated with YouTube or Google. Searches and playback contact YouTube and its media hosts. Private videos and other content requiring sign-in aren't supported. Stream quality, audio languages and captions depend on the video.

## Build

For an Apple silicon Mac with Xcode command line tools, Python 3 and Homebrew installed, run these commands from the repository root.

```sh
brew install mpv
sh scripts/install-blood.sh --version 0.0.25 --root "$PWD/.blood"
python3 desktop/build.py
open out/desktop/BloodTube.app
```

[Windows and Linux builds](desktop/README.md#portable-client) · [Development guide](docs/development.md) · [Tests](tests/README.md) · [Playback benchmarks](eval/README.md)

## License

BloodTube is free software under the [GNU GPL version 3 only](LICENSE) and comes without warranty. The release includes BloodTube source, build scripts and a matching Blood source archive. [Third-party notices](desktop/notices/README.txt) cover the components included with the app. Separately downloaded tools retain their own licenses.
