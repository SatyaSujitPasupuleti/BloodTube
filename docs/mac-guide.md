# BloodTube for macOS

A native macOS video client for Apple silicon. The list, blue navigation bar and black tab strip take inspiration from the [original iOS YouTube app](https://www.macworld.com/article/218741/apple_will_not_include_youtube_app_in_ios_6.html). The standalone Classic target (`./build.sh videos`) builds in `out/blood-first` with separate preferences and its own Google Keychain entry.

![Featured videos](../design/classic/featured.png)

Choose up to six **Topics** to customize Featured. BloodTube uses these as public YouTube search queries. For You interleaves results, followed by a section for each topic. Click a row to play. Click the creator name or blue arrow to see uploads. Use Back (⌘[) to restore your previous list and scroll position. Press ⌘L to search or paste a link.

The star toggles Favorites. Subscribe on a creator page to add a channel to local Subscriptions. History holds the last 100 distinct videos on this Mac. Guide (⌘G) opens the channel grid.

## Live TV

![Live TV tuner](../design/classic/live.png)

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

![Mac player with Big Buck Bunny at 2160p](../design/classic/now-playing.png)

Use the black transport bar to go to the previous or next video, pause, mute, seek, open PiP or enter fullscreen. The blue header has Browse, Favorite, background playback and quality. The white area below the transport shows the current resolution, creator, audio and comments.

## Fullscreen playback

Use Full Screen, press F, or double-click the video. The video fits the window without cropping. Black bars can remain when the display and video have different proportions. Controls hide after 2.5 seconds of inactivity while playing, even if the pointer rests on a button. Moving the pointer brings them back. Space toggles playback. Pausing, scrubbing or opening the inspector keeps controls visible. Escape exits fullscreen first, then returns to browsing if pressed again. Entering fullscreen closes the channel inspector so the video has the entire window.

## Picture in Picture and background playback

Choose Browse, press Escape, or use ⌘L while watching to float the current video and keep browsing. The PiP button also returns you to browsing. The optional AppKit panel keeps the video aspect ratio, remembers your width and places playback controls in the title bar. Return restores the player and closing the window stops playback. Starting another video replaces the first.

**View → Use System Picture in Picture** switches subsequent sessions to Apple's AVKit PiP. Desktop enables it by default. Video fits the system panel without added borders. Classic defaults to the AppKit panel.

By default switching apps, hiding BloodTube or minimizing the player pauses playback. Press Play to continue when you return. Check Allow background playback to keep the current video running without a floating window. This resets when opening another video. Closing the main window stops playback.

## Quality

The shared playback bar offers Play or Pause, Mute, seeking, elapsed time, PiP and Full Screen at every quality. Choose **1440p** or **2160p** for full resolution when a video offers direct VP9 video and AAC audio. BloodTube remembers the selection. Check the height under the title to confirm actual playback. The player uses libmpv with VideoToolbox and feeds frames to an Apple sample buffer layer for native Picture in Picture. Switching streams can briefly rebuffer.

Auto uses AVPlayer. HLS choices are upper limits and can exceed what AVPlayer actually plays. Source means a single combined MP4. Desktop release packages include libmpv. The standalone Classic target uses Homebrew for high-resolution playback. See the [Chrome comparison and regression eval](../eval/README.md).

## Google account

Google sign-in is hidden by default. For a single developer session launch the executable with `-EnableGoogleSignIn YES`. Then choose Account to configure a Google Cloud desktop OAuth client. See [Google setup](../docs/google.md) for client registration, sign-in, optional read-only subscriptions and sign-out. Playback always uses public streams.
