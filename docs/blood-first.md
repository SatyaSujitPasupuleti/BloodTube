# BloodTube portability plan

The starting point is Classic at `ba3e423`. Desktop builds into `out/desktop` and standalone Classic builds into `out/blood-first` with its own bundle identifier, so preferences and onboarding can differ from Classic. The shipping desktop target is still Apple silicon macOS.

## What Bloodify demonstrates

Bloodify separates window state, actions and drawing from player and library workers. They communicate over channels. Its [architecture](https://github.com/awesamarth/bloodify/blob/033a3712e2231d8a26f0102d34bb88c4e8eba99a/app/bloodify/README.md) and [state model](https://github.com/awesamarth/bloodify/blob/033a3712e2231d8a26f0102d34bb88c4e8eba99a/app/bloodify/state.blood) show how to keep work off the window thread. Its [manifest](https://github.com/awesamarth/bloodify/blob/033a3712e2231d8a26f0102d34bb88c4e8eba99a/app/bloodify/package.blood) combines Blood UI packages with an Objective-C adapter for Mac frameworks. This demonstrates an audio app on macOS. Video surfaces, hardware decoding and system PiP require separate proof.

Blood documents [desktop UI packages](https://github.com/anomalyco/blood/blob/dev/pkg/README.md), [target support](https://github.com/anomalyco/blood/blob/dev/docs/targets.md) and [per-platform FFI](https://github.com/anomalyco/blood/blob/dev/docs/guide/ffi.md). The upstream development branch can differ from local Blood 0.0.25. Verify actual builds on each OS, especially [Windows](https://github.com/anomalyco/blood/blob/dev/docs/windows-bootstrap.md).

## Two native clients

[Desktop on Mac](../desktop/mac/main.blood) owns the window and event loop with ui.app. The Classic client starts AppKit directly. Both use the same native Mac views, AVKit and embedded video adapter. The [portable desktop entry](../desktop/portable/main.blood) uses Blood UI controls and direct libmpv bindings with a separate output window. See the [build matrix](../desktop/README.md).

[Control policy](../core/controls.blood) now covers keyboards, overlay visibility, replay, startup deadlines and station failure limits. [Deck layout](../core/layout.blood) supplies the Classic transport and Live TV frames. Desktop uses responsive Blood UI rows and shares the transport and station rules.

## Classic ownership today

- [tubecore](../core/rules.blood) has no platform dependencies. It owns video ID checks, queue bounds, signed stream scores, direct playback eligibility, background playback policy, subtitle lookup and the Featured mix. [Station rules](../core/station.blood) handle channel wrapping, shuffling and repeat prevention. The host supplies bounded random draws.
- [Feed planning](../core/feeds.blood) merges topics and custom names, expands preset queries, builds the Featured mix and returns shelf and row indices. The host keeps the winning metadata and native thumbnail objects.
- [Media planning](../core/media.blood) pairs HLS renditions, ranks streams, chooses direct audio and video, and sets compressed cache limits. [Playback](../core/playback.blood) handles retry, fallback and queue transitions. [Captions](../core/captions.blood) parse JSON3 once per track. The host packs cue times once for clock lookups.
- [Layout](../core/layout.blood) supplies window, transport and guide geometry. [Chrome](../core/chrome.blood) describes the navigation bars, player frame and button appearance. AppKit executes the drawing commands and supplies system fonts, symbols and focus rings.
- [The Mac entry point](../videos/main.blood) exposes [the native interface](../videos/Core.h). Model calls exchange UTF-8 data. Drawing, layout and playback ticks use borrowed buffers or scalars. Decoded frames stay on the native media path.
- AppKit still owns view creation, event dispatch, preference storage, network requests, asynchronous callbacks and some controller state. The adapter invokes bdlp, validates URLs, binds audio tracks and drives AVPlayer, libmpv and AVKit PiP.

## Portable behavior and the Mac boundary

| Behavior in Blood | Work the Mac host still performs |
| --- | --- |
| [Selection](../core/selection.blood) chooses quality, preferred audio, station transitions and guide navigation. | AVFoundation and libmpv apply the selection. AppKit translates keyboard events and observes the active media option. |
| [Feed editing](../core/feeds.blood) handles validation, defaults, cancellation, duplicate additions and the next channel. | AppKit reads the sheet and writes accepted preferences. |
| [Shelf pages](../core/page.blood) and [listings](../core/listings.blood) compute geometry, paging, selected cells, empty states and accessibility strings. | The host creates native controls and shares cached images between the guide and shelves. |
| [Pointer handling](../core/controls.blood) decides when to reveal controls, swallow a click or toggle fullscreen. | The host performs hit tests, monitors the pointer and calls the window manager. |
| [Player session](../core/session.blood) chooses the queue, PiP teardown, background permission, timeline and clock state. | The controller reads native player observations, handles callbacks and applies changes to AppKit and AVKit. |
| [Desktop commands](../core/interface.blood) supply menus, shortcuts, transport labels and action identifiers. | AppKit maps identifiers to selectors and installs the native controls. |
| [Navigation](../core/navigation.blood) builds search actions, tracks scroll position, decides when to restore or reload a section and rejects stale results. | NSURLComponents decodes URLs. The controller keeps the original result objects and applies the saved page state. |
| [Account menus](../core/account.blood) select actions from capability flags and validate subscription rows. | The host keeps credentials in Keychain, runs OAuth and binds the native sheet. Sign-in stays disabled by default. |
| [Extractor requests](../core/catalog.blood) set arguments, deadlines and failure messages. | A shared subprocess adapter launches the bundled helper, drains its output and handles cancellation. |
| [Guide listings](../core/listings.blood) define labels, paging actions, accessibility hints and the selected station. | AppKit binds the controls and measures the preview title. |
| [Playback options](../core/options.blood) choose audio and quality menu entries and selection. | The host binds entries to media tracks and applies player changes. |
| [Library edits](../core/library.blood) choose which entries and fields to keep in history, subscriptions and favorites. | The adapter writes the resulting entries to user defaults. |
| [Catalog](../core/catalog.blood) validates identifiers, decodes format metadata and chooses uploads. [Stations](../core/station.blood) allocate channels, guard against stale tuning results and shuffle eligible recordings. | The host runs the extractor, validates network destinations, caches native images and supplies random draws. |
| [Details](../core/details.blood) builds descriptions, comments, creator badges and accessibility announcements. | macOS localizes date and number values, renders attributed text and delivers announcements. |
| [Receiver](../core/receiver.blood) and [chrome](../core/chrome.blood) specify drawing operations. [Panels](../core/panels.blood) computes the PiP aspect fit, floating panel size and inspector geometry. | Cocoa applies drawing operations, lays out native views, monitors windows and performs Core Animation and AVKit handoffs. |

The line count includes both sides of the bridge. A higher Blood percentage alone cannot establish how much of the UI is portable. Track absolute native lines as well. The remaining controller files still combine OS calls with decisions about view visibility, event sequencing and request lifetimes.

## Verification from a source archive

A normal checkout runs `BT_EVAL_SPACE=<inactive-id> make parity` after setup. It recompiles Classic at `06dbb5d` and compares the rendered pixel buffers. Without Git history, set `BT_CLASSIC_PNG=1` as well. That mode compares the complete encoded PNG files with SHA-256 digests from the previously verified Classic render. It is sensitive to OS font, color-profile and PNG encoder changes. A failed comparison needs investigation before updating a baseline. Both modes check the source fingerprint before and after the suite and use the same live performance budgets.

## Next slices and release gates

1. Move remaining view visibility and player lifecycle decisions into state transitions with explicit input events. Keep native media handles, timer sources, network tasks and keyboard focus in the host.
2. Extend the Mac integration to the other platform hosts using their native surface APIs. Verify focus, accessibility, scaling, resize and fullscreen before migrating browse and player views. If native embedding is unavailable, keep a small surface adapter per OS. Avoid copying decoded 4K frames through the model.
3. Exercise libmpv on each platform with the same playback commands and events. Keep AVKit system PiP and Apple-specific services in the Mac adapter. Verify floating playback independently on Windows and Linux, including Wayland compositor behavior. Package and validate the extractor and media libraries per target.
4. Run [the isolated core check](../eval/core.py) on each native toolchain. On Mac run `make parity` with an inactive Space for [the full gate](../eval/parity.py) after each migration. It checks 16 Desktop scenarios or 15 Classic scenarios and compares seven against performance budgets. The eval host overrides playback eligibility, so the direct policy tests matter. Add native window and media probes plus measured budgets for each new OS before calling it supported.
