Turn a topic into a TV channel, save favorite videos and keep watching while you browse. On Mac, **Browse** moves your video into native Picture in Picture.

### Choose your download

- **Apple silicon Mac, macOS 15+** — Unzip `BloodTube-macos-arm64.zip` and move BloodTube to Applications. The app is ad-hoc signed and has no Apple notarization.
- **Windows 11 x64** — Extract `BloodTube-windows-x64.zip` and run `BloodTube.exe`. Keep the folder together. The app is unsigned and requires Direct3D 12.
- **Ubuntu 24.04 x64** — Download `BloodTube-linux-x64.deb`. In that folder run `sudo apt install ./BloodTube-linux-x64.deb`, then `bloodtube`. A Vulkan driver is required.

**Keep your internet connection active on first launch.** The first window may take a few minutes to appear. BloodTube downloads and checks the video helper from GitHub. Mac and Windows also fetch the player, while Ubuntu uses APT for playback and downloads the graphics library on first launch. macOS and Windows may display a security warning or block startup.

### Source and verification

BloodTube is licensed under GPLv3 only, without warranty. Download GitHub’s **Source code** ZIP or tarball for the matching app source and build scripts. **Blood-source.tar.gz** provides the corresponding Blood compiler, runtime and UI source. **SHA256SUMS** lists the checksums of the three installers and Blood source archive. External runtimes retain their respective licenses.
