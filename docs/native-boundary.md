# BloodTube macOS boundary audit

The migration target is a host that translates native events into Blood input, applies returned operations and owns native resources. The number of lines in a language is a secondary measure. A passing screenshot does not establish ownership of application state.

## Native source inventory

This snapshot counts the same nonblank, non-comment implementation lines as `make stats`. It includes declarations and implementation headers. The repository's macOS entry point under `desktop/mac` is Blood. The native files below are relative to `videos/`.

| Directory | Obj-C/C lines | Files and retained work |
| --- | ---: | --- |
| Root | 563 | Native.m hosts AppKit and NSTask, forwards events and stores handles. Core.h declares the ABI. Model.h copies JSON and binds indices to native objects. |
| playback | 1,496 | PlaybackController, Language, Subtitles and Media bind player and track handles. Fullscreen, PlayerLayout, FloatingPlayer and PictureInPicture operate windows and layers. MPV, FramePool, CaptionPiP and PiPGeometry own decoder calls, native buffers, accelerated compositing and frame copies. |
| browser | 1,003 | BrowseController, ClassicController and GuideController bind results, scroll views and sheets. Classic and Guide paint AppKit commands. Artwork owns downloads and cache handles. VideoDetails manages inspector views, localized values and process handles. |
| account | 316 | GoogleAccount binds credentials, Keychain, browser, loopback socket, network tasks, system randomness and native dialogs. |
| live | 247 | LiveController binds lineups, preferences and sheets. LiveTV supplies random draws, delivers animation ticks and paints receiver commands. |
| ui | 219 | Style translates selectors, colors, fonts and drawing operations. WindowControls instantiates and registers AppKit views and applies presentation changes. |
| Total | 3,844 | 27 native source files. |

These counts describe the current implementation. They do not prove that every individual operation is platform-specific. The release gate still requires an uninterrupted run on an awake, unlocked Mac.

## Responsibilities reviewed

| Area | Blood decisions | macOS integration | Native bindings to review |
| --- | --- | --- | --- |
| [Window and PiP](../videos/playback/PictureInPicture.h) | [Window sessions, restoration and ordered teardown](../core/lifecycle.blood), [visibility, transitions and pending navigation](../core/picture.blood), [departure, retries and handoff](../core/playback.blood), [panel placement, timing and commands](../core/panels.blood) | AVKit delegates, sample layers, panel geometry, focus, event delivery | Native controller identity and timer delivery |
| [Player](../videos/playback/PlaybackController.h) | [Queue, opening and status](../core/session.blood), [transport actions and refresh scheduling](../core/transport.blood), [source lifetime and ordered playback commands](../core/engine.blood), [options](../core/options.blood), [stream and decoder configuration](../core/sources.blood) | Native players, track handles, clocks, observation, seek and media configuration | Native player observation and track menu bindings |
| [Controls](../videos/playback/Fullscreen.h) | [Cinema transitions, shortcut routing, overlay visibility and fades](../core/controls.blood), [expansion](../core/picture.blood), [control groups and glyphs](../core/interface.blood) | AppKit input translation and animation, window fullscreen APIs | Event translation, focus and surface bindings |
| [Subtitles](../videos/playback/Subtitles.h) | [Track enumeration, preferences, request generation, menu model, cues, transport, painting geometry and layout](../core/captions.blood) | URL parsing, localized sorting, network cancellation, native text measurement and rasterization | Localized menu construction and URL handle binding |
| [Live TV](../videos/live/LiveController.h) | [Station state, tuning, request invalidation, feed persistence decisions, command order, retries and cache](../core/television.blood), [LCD paint and motion timing](../core/receiver.blood), [filtering and shuffle order](../core/catalog.blood), feed editing | System randomness, network, native sheets, controls and lineup handles | Station label and deck object bindings |
| [Browsing](../videos/browser/BrowseController.h) | [Navigation, search, inspector and library actions](../core/browser_actions.blood), [library identity, membership and edits](../core/library.blood), [request planning](../core/navigation.blood), [shelf and station completion](../core/browse.blood), [Back stack and Featured pinning](../core/history.blood), [shelf projection, tile layout and membership](../core/page.blood), [guide](../core/listings.blood), [Guide and shelf drawing](../core/guide_paint.blood), [channel metadata](../core/results.blood), [creator lookup](../core/details.blood) | Native scrolling, controls, artwork cache, opaque result array handles | Result handle retention and local action bindings |
| [Video details](../videos/browser/VideoDetails.h) | [Labels, metadata, creator badges, count pluralization, comment generations, retry and cancellation](../core/details.blood) | AppKit controls and text, date and number localization, task cancellation | Inspector toggle and channel navigation bindings |
| [Account](../videos/account/GoogleAccount.h) | [Account menu, scopes, client requirements, authorization fields, refresh selection, permission and identity checks, HTTP errors and subscription pagination](../core/account.blood) | Keychain, native web login callback, URLSession and file selection | Secret and credential binding. Sign-in remains behind its flag. |
| [Host](../videos/Native.m) | [Application controls](../core/interface.blood) and [browser model and window defaults](../core/browser.blood), [extractor result parsing](../core/results.blood) | AppKit window and menu construction, selector binding, subprocess handling | Remaining labels and control bindings |

## Window composition and browsing

[Control definitions](../core/interface.blood) and [field descriptions](../core/widgets.blood) specify order, shortcuts, accessibility text, feature gates and overlay membership. [WindowControls](../videos/ui/WindowControls.h) maps these to AppKit classes, selectors, key modifiers and native control references. [Presentation](../core/presentation.blood) defines the visibility and availability changes for initial setup, browser and player transitions, metadata, tuning and signal loss, adaptive and direct rendering, and layout during PiP. AppKit applies the changes to its view registry. Only named controls change, preserving decoder state while browsing. The native adapter still binds the dynamic queue and inspector controls and reads back the current view visibility for event processing.

[Home events](../core/home.blood) sequence first presentation, topic editing, cancellation, persistence and Featured loading. AppKit presents the sheet and reads and writes user defaults. [History](../core/history.blood) sequences context restoration, reload or cached page binding, library refresh, rendering and scrolling. The host holds result objects by handle. Guide label specifications, well highlights, cell actions and shelf favorite bindings come from Blood. AppKit measures and draws text and forwards native events. [Guide input](../core/selection.blood) handles focus, repeated selection, page distance and event consumption. Blood resets the per-window cursor on load, updates it on selection and derives page capacity from the layout. The host allocates the three-word buffer and copies row and column into display readouts. It sends key codes and responder observations to [the input bridge](../videos/selection.blood). The [bridge tests](../tests/macos/PiPGeometry.m) check the selection after Live TV input, resizing and reset.

[Browsing](../core/navigation.blood) specifies the order of section changes, Guide reset, cover retention, local library loading, tuning and asynchronous work. [Shelf and station replies](../core/browse.blood) return an empty command list for superseded requests and duplicate results. History entries carry the completion bitmap so Back can reload incomplete pages. The host still retains array handles, projects the current section into AppKit and supplies the scroll offset.

[Window width and section](../core/browser.blood) determine whether to render shelves, the receiver, the Guide or wait for layout. [Guide preview selection](../core/listings.blood) maps the current coordinates to a flattened video handle and derives tuning, saved state and the topic line. The same projection returns playback order and a creator ID per channel cell. An invalid column disables Play and Save. [Shelves](../core/page.blood) supply the source handle for Subscribe. The host formats view counts and maps returned indices to native video dictionaries.

## Account and control boundaries

The preference adapter reads the feature flag. Blood omits the Account field from both standalone and embedded configurations unless sign-in is enabled. [Account policy](../core/account.blood) supplies request endpoints, fields, consent scope, file limit and timeouts. The adapter reads client files and reports suffix and secret presence. It retains credentials, PKCE material, email and identifiers locally. Blood sees scope text and presence or equality flags, decides whether to reuse a refresh token, and rejects missing or mismatched identity data. [Account flow](../core/account_flow.blood) advances authorization, storage, cancellation, permission prompts and subscription pages. The host binds the returned actions to native callbacks and presents the requested picker. The tests use synthetic observations. They do not perform browser sign-in or exercise a live Keychain account.

[Window input](../core/window_input.blood) routes the same arrows to Guide focus or receiver tuning, handles sheet and modifier suppression and decides whether to consume the event. The Mac adapter translates virtual keys and matches the signed channel step to the native receiver button. [Display state](../core/controls.blood) owns the last activity time and receiver fade transitions. The host mirrors the returned time, fade and fullscreen fields, supplies the monotonic clock and performs the AppKit animations.

[Cinema input](../core/controls.blood) distinguishes a window entering fullscreen while browsing from a video presented in an already fullscreen window. System shortcuts wake controls while remaining available to macOS. [Button painting](../core/chrome.blood) consumes measured text dimensions and focus observations and returns caption positions, clipping, play geometry and focus rings. AppKit maps selectors and key codes, measures system fonts, and executes the draw operations.

[Transport actions](../core/transport.blood) order replay, pause, sound changes and queue selection. The periodic refresh plan can update the Guide while maintaining the floating video. The host delivers native time, player, mouse and focus observations through fixed buffers on the refresh path. [Deck state](../core/session.blood) controls the seek thumb during dragging and the replay glyph at end of stream. [Player layout](../core/layout.blood) selects the surface style and uses the same window geometry for the inspector and playback controls.

## Picture and captions

Blood stores the remaining PiP attempts and watchdog phase with the window session. The host schedules a callback with the captured controller and media generation. Blood rejects obsolete observations and decides when to request startup or release a failed panel. A successful start clears the waiting state before the timer returns. [Panel geometry](../core/panels.blood) tests the one-point tolerance and computes scale and anchor placement. Core Animation converts coordinates between layers, reports raster containment and applies the transform.

The [window session](../core/lifecycle.blood) tracks resignation, hiding and minimization independently, including across media changes. Native delegates report object identity and localized errors. Blood rejects outdated controller callbacks, decides whether to restore the player and supplies the reply to the native completion handler. [Session tests](../core/lifecycle_test.blood) cover simultaneous visibility causes and replaced controllers.

[Window sessions](../core/lifecycle.blood) keep the active picture state, pending destination, search focus request and media generation together. Opening a replacement during system PiP retains only the native video handle and asks the panel to close. Blood consumes the destination on close and re-evaluates the queue when playback can start. A deferred video cannot start a metadata request early. Teardown and new media requests advance the generation, so late results for the old player are ignored.

[Floating panel setup](../core/lifecycle.blood) checks the media generation again after presenting the browser, then orders the bridge teardown, panel creation or reuse, surface attachment, caption sync and display. The host retains the window, views and AVFoundation objects. [Sizing](../core/panels.blood) prefers the current width during live resizing and the saved width when reopening the panel.

The Mac client commits the returned session before executing commands. This matters when a native callback arrives during teardown. It holds AVKit and libmpv objects, applies view and responder changes, binds the queue to the original video dictionaries and mirrors the floating flag for callbacks. [Session tests](../core/lifecycle_test.blood) exercise serialization, duplicate closes, restoration, delayed search focus, TV departure and replacement. The [Mac bridge test](../tests/macos/PiPGeometry.m) also passes a synthetic selection through the production opening and close entry points.

[Pending navigation](../core/picture.blood) holds a single destination. A new video or station supersedes the previous choice. Closing the floating window consumes that choice once, even when AVKit reports another close. Search focus is deferred until the browser appears. AppKit retains the video dictionary and delivers focus and playback operations.

[Caption delivery](../core/captions.blood) compares the track generation, active cue and destination. It chooses between inline text, panel text and rasterized sample captions and clears stale images. Blood specifies measurement constraints, text and background frames, padding, opacity and pixel placement. AppKit measures the selected font and rasterizes the cue. Accelerate and the media frameworks scale and composite the pixels into native buffers.

## Receiver and playback status

[Station transitions](../core/television.blood) order persistence, teardown, binding and playback. Closing the previous player can send a synchronous end event. Blood schedules the new snapshot after teardown, then requests presentation, lookup or cached playback. The adapter supplies the saved channels and sheet response, applies settings writes, holds opaque lineups and passes request generations back with results. It also mirrors the current station fields read by native controls and the live evaluator.

[Receiver actions](../core/television.blood) expand tuning, signal loss and exit into ordered operations. The adapter binds the resulting station snapshot, manages native deck references and dispatches drawing and media calls. [Station tests](../core/television_test.blood) verify the order of deck release, media detachment, status presentation and replacement requests.

[Receiver paint](../core/receiver.blood) specifies dial labels, afterglow eligibility, text positions, shadow, glass order and colors. The host draws monospaced glyphs with AppKit, schedules timer callbacks and checks the bound dial object's identity before applying an animation sample.

[Player status](../core/session.blood) provides a message plus independent loading and resolution fields for departure and author visibility. The bridge suppresses repeated resolution updates. Native error descriptions can replace the message without affecting either field. Both AVKit sample sources share one controller setup path. Blood calculates the fitted caption inset from the displayed picture height.

## Drawing and control bindings

[Control groups](../core/interface.blood) describe window and transport frame order, fullscreen overlay membership, compact controls, Live TV fades and hidden metadata. AppKit binds those names once when constructing the window. Button state selects a symbol independently of the title. The [interface tests](../core/interface_test.blood) check that the video surface stays outside the fading controls and the receiver keeps quality selection visible.

[Guide and shelf drawing](../core/guide_paint.blood) produces bounded sequences of ten-scalar commands. The native renderer supplies image dimensions, number formatting, text metrics, keyboard focus color and graphics context operations. The [paint tests](../core/guide_paint_test.blood) check full shelf thumbnail coverage, preview scaling, clipping order, maximum command counts and keyboard hint bindings.

## Video details

The [inspector](../core/details.blood) supplies button roles, titles, tab selection and frames. The Guide and inspector share a native button constructor that binds selectors and instantiates AppKit controls. The [Classic palette](../core/palette.blood) maps style roles to gray, RGB or semantic system colors. AppKit resolves dynamic colors and renders the result.

[Discussion state](../core/details.blood) is scoped to one inspector. About hides the discussion without cancelling an in-flight read. A successful response is cached even if it contains zero comments. Only an explicit retry creates a fresh generation after failure. Detaching the inspector closes the state and requests cancellation. Blood owns the normalized document and comment cache. It checks the extractor exit status, payload shape and localized digit count before accepting a delivery. The [inspector tests](../core/details_test.blood) distinguish a valid empty response from a malformed one or a failed process. The host supplies native digits alongside numeric values. Blood selects count labels, ordering and plural forms, omits empty paragraphs and assigns semantic text colors. [Mac tests](../tests/macos/VideoDetailsTests.m) verify the resulting document and color roles through the same bridge used by the inspector. Native code retains the extractor task and an opaque session snapshot, localizes numbers and dates and renders attributed strings. The [header commands](../core/chrome.blood) and [media split](../core/layout.blood) keep the scroll boundary and player placement in Blood.

Creator lookup checks the page generation and whether the originating control is still visible before it can open a channel or show an error. Blood issues the URL, generation and ordered link updates. The host supplies those observations, invokes the extractor and binds the result. The inspector session orders task cancellation, dismissal and channel notification. AppKit executes those commands.

## Browser requests

[Page transitions](../core/page_session.blood) combine navigation and history in one call. Search terms, creator identity, upload URL, error message, request token and completion flags travel together. Back either binds a cached page with a new token or reissues an unfinished request without capturing the departing page twice. [Browse replies](../core/browse.blood) select the first successful Featured shelf and store its group and row in the progress snapshot. [History](../core/history.blood) preserves those coordinates for reusable pages and retains each existing native handle once, including a pin that outlives stack eviction. Entries requiring a reload keep navigation context without retaining partial video arrays. The [Mac adapter](../videos/browser/ClassicController.h) reads scroll position, stores reusable arrays and resolves the returned preview coordinates against them. The Guide uses its own selection projection. [Tests](../core/page_session_test.blood) exercise a late reply after Back, an interrupted channel load and a round trip through pinned Featured.

[BrowseProgress](../core/browse.blood) assigns a request token and one completion flag per input. Only the first successful nonempty Featured reply selects a hero. Each Guide reply contributes channel IDs for its own shelf. The core reserves channels, fills extra slots after the final shelf, and tracks pending station lookups. The host retains indexed video dictionaries and projects the current completion flags, topics and pending IDs for rendering and the existing eval. Back restores completed pages with a fresh request generation. Incomplete pages re-enter the regular load path.

[Guide focus](../core/listings.blood) interprets program tags and clamps keyboard movement to the destination row. AppKit provides row lengths and applies the selected coordinates. The [browser tests](../core/browse_test.blood) exercise early, late and duplicate results, focus on short rows, startup and history invalidation.

## Station transitions

The Live controller passes the last Blood snapshot to each station event. Blood returns channels, selected topic, rotation slot, failure count, activity and cache order along with a request generation. The host binds the returned fields to native controls and the existing eval observations. AppKit retains the actual lineup arrays and AVPlayer object identities. A late lineup must match the current request. End notifications must belong to the current adaptive item and have no active direct decoder. The [transition tests](../core/television_test.blood) cover these conditions and preservation of a playing feed during editing.

## Playback transitions

[The Blood engine](../core/engine.blood) takes one event, the previous state and the current media observations. It returns the next state and an ordered list of commands. The [Mac bridge](../videos/playback.blood) serializes the state into six numeric slots per player. The host applies the commands after the new state is available so an immediate source open can safely report its result. A paused player retains its original position when a direct decoder times out.

The sixth slot distinguishes initial quality selection, manual quality changes and audio changes. An audio replacement opens paused with the proposed track. A successful open commits the preference and resumes only when the previous playback state and visibility allow it. A rejected open restores the menu without resetting the source or its clock. The [media model](../core/media.blood) resolves the original language and supplies shared libmpv configuration. The host supplies VideoToolbox, the platform URL parser and native buffer handles.

The [player presentation](../core/panels.blood) provides deck and floating button states by action, the caption pool limit and frame interval, and [decoder binding sequences](../core/engine.blood) for inline and floating playback. The host attaches views and layers, allocates pixel buffers, and installs the timer. The [window defaults](../core/browser.blood) specify persistent keys shared with Classic. AppKit reads and writes the associated defaults.

Blood determines whether the presentation clock should run and whether drift requires realignment. CoreMedia applies the time and rate. AppKit manages the process activity used during playback.

The state stays local to the player. Video frames, native objects, and media URLs stay outside this transition. The host supplies a monotonic time and runs the player APIs on the UI thread. [Core tests](../core/engine_test.blood) cover transition ordering. [Mac bridge tests](../tests/macos/PiPGeometry.m) check that the field and command numbers agree across the language boundary.

## Media sources and track selection

[Playback sources](../core/sources.blood) assigns response-local identities to validated URLs, pairs each adaptive playlist with its levels, and selects the video, header and audio for each direct resolution. Foundation supplies the scheme, normalized host, presence of user information and canonical address. Blood rejects credentials, non-HTTPS schemes and hosts outside the relevant service domain. It specifies the format fields and header to extract. The Mac adapter passes canonical URL strings and individual user-agent values to the core. URLs remain transient and stay out of the engine state.

[Playback setup and metadata](../core/session.blood) specify the initial player reset, queue buttons, quality menu reset, and the order of caption, stream and audio binding before playback. A stale callback returns no operations. Blood distinguishes a failed live item from an ordinary playback error and checks the creator identifier before enabling the author link. Native code retains the extractor payload and invokes the media and view bindings.

[Quality changes](../core/engine.blood) distinguish initial setup from user selection and decide whether an adaptive replacement can resume at the previous rate. The host writes the requested limit to user defaults and applies the returned rate policy to AVPlayer. [Audio sessions](../core/audio_session.blood) track preference, loading generation, pending selection and accepted direct tracks. AVPlayer supplies the observed option index. Blood derives the checkmark from that observation and rejects stale loads.

The direct decoder and language menu share [language selection](../core/options.blood). Blood supplies the libmpv options including start position, mute and cache sizes. The adapter applies these options, binds VideoToolbox and supplies the audio URL through the libmpv node API. Blood selects the decode queue depth, buffer allocation limits and retry timing. CoreVideo owns the output buffers. The host retries at the steady limit for the first 1.5 ms before allowing temporary allocations up to the burst limit within the same 8 ms deadline.

[Subtitle selection](../core/captions.blood) distinguishes explicit user preferences from automatic restoration. The adapter assigns transient handles in extractor order before sorting titles using the system locale. Blood picks the earliest validated source per key and derives the menu checkmark and button state from the current track. A failed track produces a timed warning without changing the saved preference. The host cancels URLSession tasks, stores preferences, schedules warning expiry and transfers the returned times to a contiguous buffer. [Tests](../core/captions_test.blood) cover stale requests, duplicate replies and warning expiry after switching languages.

## Checks

Use the existing make test and make parity targets. The live harness overrides playback eligibility, so test overlapping visibility events directly in [picture_test.blood](../core/picture_test.blood). Preserve the original Classic comparison, live scenarios, performance limits and source fingerprint checks. Windows and Linux compiler checks alone cannot verify native runtime behavior.

## Session termination

[Window lifecycle](../core/lifecycle.blood) treats closing the window and unmounting the client as the same terminal event. Blood invalidates requests, removes monitoring, closes account work and stops PiP through ordered host commands. Duplicate close events and late picture callbacks cannot reopen that session.

[Account flow](../core/account_flow.blood) checks the current phase before accepting HTTP and storage callbacks, including failures during import, save and removal. The host binds credentials and performs the requested Keychain and network operations. Tests use synthetic events with sign-in hidden.

## Rendering and station handoff

The [decoder budget](../core/sources.blood) selects steady or burst allocation, retry delay and the inline and picture deadlines. The [libmpv adapter](../videos/playback/MPV.h) samples the monotonic clock, allocates Core Video buffers, observes AVKit readiness and sleeps on the render queue. Its scalar calls into Blood avoid serialization during a frame.

[Player chrome](../core/chrome.blood) emits the black picture surface and the appropriate overlay, suppressing both headers in fullscreen. The [tuner](../core/television.blood) supplies the on-air heading. [Window lifecycle](../core/lifecycle.blood) orders station activation, queue adoption, banner binding, controls and heading after pending PiP navigation clears. AppKit retains the deck and binds the selected program to views.

## Caption and browsing callbacks

[Track transitions](../core/captions.blood) issue ordered preference, button, task and presentation operations. A replacement cancels a pending download. A completed request releases its task. Stale responses and timeouts issue no operations. Blood selects the caption clock and invalidates the detached picture target while retaining the inline cue. AppKit samples player time, renders attributed text and binds raster images to native frames.

[Window restoration](../core/lifecycle.blood) reinstates player controls and cinema presentation before requesting foreground focus. A repeated restore while the panel is closing is acknowledged without reactivating the app. The host handles AppKit activation and focus. The inactive-Space evaluation overrides foreground activation, so it cannot verify the actual desktop focus transition.

[Navigation](../core/navigation.blood) assigns each shelf request a generation, slot and creator collection flag. [Guide completion](../core/browse.blood) assigns station slots in nomination order. Both use the same native extractor callback. The platform retains result arrays, forwards observations and binds Blood snapshots to the fields used by the views and Classic comparison fixtures.

## Resize and measured layout

[Window placement](../core/layout.blood) validates the binding counts before returning media and inspector slots, the details title index, control visibility, browser redraw and surface selection. [Interface styles](../core/interface.blood) supply the controls inheriting each appearance and the Classic gloss stops. AppKit reports actual window dimensions, resolves system appearances and sets view frames.

[Presentation geometry](../core/panels.blood) uses a shared aspect-fit calculation for decoded inline frames and picture panels. It rejects inline writes if the display has left the view or AVKit has acquired its controller. AppKit reports the layer relationship and performs the transaction. Blood provides both floating content sizes. AppKit adds the window decoration and reports the resulting frame before Blood positions it on the display.

[Guide painting](../core/guide_paint.blood) converts measured line height and text extent into the final centered label and positions scaled artwork inside its clip. The native renderer measures fonts, clips to the rounded path and draws images and glyphs.

## Audio and quality handoff

[The audio session](../core/audio_session.blood) orders menu resets, discovery, native group binding, preference application and synchronization. The host supplies identity and availability observations from AVFoundation. Empty and failed lookups end the current request. Stale or duplicate replies cannot bind a group. A native checkmark follows AVPlayer's actual selection.

Blood maps a direct menu slot to a proposed language, including the optional default entry. [Decoder selection](../core/sources.blood) resolves the requested height and soundtrack together. An explicit switch fails if the dub is missing. Only a successful decoder open commits the staged value. The host retains the transient media resources and supplies localized names.

[The engine](../core/engine.blood) orders replacement, exact seek, rate restoration and renewed track discovery. It also orders first-frame presentation, history recording, stream exhaustion and audio failure feedback. The Mac adapter captures the native time and rate before replacement, performs player operations and reports the decoder result.

## Request ownership

[Account flow](../core/account_flow.blood) selects the method, endpoint, grant, pagination query and response handler. A request serial and phase must both match before a response is delivered. A consumed response cannot be replayed. The subscription picker returns a row index that Blood checks against the current page. The native adapter supplies credentials, binds opaque page tokens and executes requests. [Callback policy](../core/account.blood) checks the method, path, field names, state match and presence of an authorization result. The host uses the system URL parser, compares the nonce locally and owns the loopback socket. Sign-in remains hidden. Tests cover synthetic responses and redirect parsing without opening a real account.

[Extractor requests](../core/catalog.blood) now travel with the initiating shelf, station, creator or playback command. The host launches the supplied argument vector and honors the supplied timeout. It no longer infers playlist mode. Comment validation checks the full UTF-8 identifier in Blood before accepting a matching response.

## Startup, clocks and event delivery

[Host planning](../core/browser.blood) describes the startup order for an embedded window and a standalone window. The embedded Blood loop delivers ticks. Standalone AppKit retains two timers with weak callback targets and uses the same configured intervals. [Shutdown](../core/lifecycle.blood) orders timer cancellation and observer removal before media teardown. The native adapter resolves the host window by title, rejects a duplicate mount and binds each startup operation to AppKit.

[Window fields](../core/widgets.blood) define all 23 controls in installation order. [Browser configuration](../core/browser.blood) filters optional fields before installation. [Mac bindings](../videos/bindings.blood) translate known events to a fixed list of AppKit selectors. The adapter resolves those selectors and binds the supplied views and shortcuts. Guide preview, player transport and shelf playback have distinct events. [Model tests](../core/interface_test.blood) check ordering and opt-in behavior. [Binding tests](../tests/macos/Rules.blood) cover generated menus, fields and action groups. [Adapter tests](../tests/macos/GuideTests.m) check that each target class implements its selectors. [Pointer routing](../core/controls.blood) suppresses player actions while browsing or presenting a sheet. The bridge test sends the same double-click in all three contexts and checks reveal, expansion and consumption independently.

## Artwork delivery and decoder release

[Artwork policy](../core/artwork.blood) selects the preview or shelf resource and decides whether to clear, display, join or fetch. Failure releases the request so the next view can retry. Blood checks the active download identity on completion and the current view binding before publication. [The Mac adapter](../videos/browser/Artwork.h) holds NSCache entries, URLSession tasks and weak references to AppKit views. Terminal window teardown cancels outstanding tasks. Completion handlers hold weak references to the controller and the download.

The pixel eval replaces remote images with fixtures. [Adapter tests](../tests/macos/VideoDetailsTests.m) independently inject completions for shared thumbnails, rebound views, failed requests, cache hits and closed windows. These tests do not depend on live image servers.

[Decoder release](../core/engine.blood) uses two observations, whether a direct player exists and whether its surface is inline. Blood orders shutdown, surface return and control restoration. [Player presentation](../core/panels.blood) also orders source changes and media shutdown. AppKit applies the native view moves, AVPlayer associations, menu binding and decoder calls.

## Subtitle handles and shared display metadata

[Caption candidates](../core/captions.blood) receive stable one-based identifiers before URL validation. Foundation parses the candidate URLs, retains accepted NSURL objects under their original identifiers and sorts the corresponding display options using the user's locale. Blood chooses the first accepted candidate per track, creates the key-to-handle map, restores the selection and sets checkmarks and automatic grouping. The menu contains no signed addresses. The native test rejects the first URL and sorts the fallback ahead of the preferred source to exercise both ordering constraints.

[Display rows](../core/page.blood) normalize missing extractor fields and preserve the indices of empty entries for both shelves and the Guide. NSNumberFormatter supplies locale-specific digits. Blood formats the view count, chooses the creator call to action and formats the runtime. Guide cells cache their runtime when bound to a native item and invalidate it when the binding changes.

## Picture ownership and resize callbacks

[Window sessions](../core/lifecycle.blood) identify the current picture owner as the player view, AVKit controller or mini window. Blood receives native object identity observations separately from that owner. It rejects stale callbacks, cancels startup retries during restoration and decides whether a mini close should stop the current video. Startup plans order source binding, delegate registration, caption synchronization and controller readiness checks. The Mac adapter holds the actual sample delegate, layer and controller.

The active mini session receives the previously saved width from user defaults. Blood accepts a changed positive width at the end of a live resize and issues persistence and layout commands. A late resize after restoration cannot change that preference. The native panel resize observer passes sample availability and AVKit activity to Blood. [Lifecycle tests](../core/lifecycle_test.blood) cover ownership changes, stale closes, failed bindings, watchdog cancellation, duplicate resize notifications and both sample sources. The live evaluation exercises resize and restoration at 1080p and 4K.

## Live TV program identity and feed dialogs

[Station transitions](../core/television.blood) emit a playback request containing the selected slot, channel banner and heading. A normal video has no station slot. [Queue planning](../core/session.blood) uses the request to select the station deck and background playback behavior. A deferred selection travels with the [window session](../core/lifecycle.blood) and is consumed once when PiP closes. Selecting another video or channel supersedes the old presentation. The Mac host passes the original video handle through without copying it or adding private fields.

Blood checks the current request, pending request and active station before authorizing a shuffle. [Rotation planning](../core/catalog.blood) filters the handles and determines the random bounds. A single survivor needs no draw. A spare swap is requested only when the previous video is eligible. The [Blood adapter](../videos/catalog.blood) calls the native uniform random primitive, then commits the order through the tuner before returning cache and playback commands. AppKit holds native arrays by query and binds the resulting slots. [Rotation tests](../core/catalog_test.blood) exercise the bounds and the [Mac bridge tests](../tests/macos/VideoDetailsTests.m) replay a duplicate delivery and check object identity across a rotation. Readouts for the active topic, slot, failures, channels and error remain available to the existing Mac evaluation harness.

First-use, add and edit dialogs now come from the station transition. Blood suppresses overlapping sheets and rejects late responses after shutdown. AppKit constructs the alert, reads checkboxes and text, and sends the modal result. [Receiver tests](../core/television_test.blood) cover duplicate and stale responses, edits and teardown. The [bridge tests](../tests/macos/VideoDetailsTests.m) verify that the selected slot and heading survive serialization.

## Account sheets and native effects

[Browser actions](../core/browser_actions.blood) require the optional account control, an open window, no attached sheet and no active account session. Google sign-in remains off by default. [Account flow](../core/account_flow.blood) specifies each sheet's reply event and presentation number. A late reply from a previous presentation cannot select a channel on a subsequent page. Blood chooses whether to bind the local email as the title, which refresh source to use, which response decoder to invoke, and when to dismiss after channel selection or opening the console.

[The Mac host](../videos/account/GoogleAccount.h) presents sheets and implements native effects. Only the event observations and portable state are serialized into the account transition. Native callback data, including tokens, identity fields, Keychain records and the page cursor, is bound separately. The subscriptions parser still reads the YouTube response to extract public channel data and the opaque next-page cursor. Credentials never form part of the portable account session.

[Adapter coverage](../tests/macos/VideoDetailsTests.m) substitutes in-memory handlers for authorization, network requests and storage. It exercises the path from the sign-in menu through a verified profile and shutdown. [Core tests](../core/account_flow_test.blood) cover stale picker replies, missing client configuration and credential source selection. These tests do not exercise a live Google account.

## Classic drawing and receiver textures

[Control plans](../core/chrome.blood) resolve button roles and supply explicit rim opacity. [Listing plans](../core/guide_paint.blood) choose artwork backing and place measured symbols on whole points. [Receiver plans](../core/receiver.blood) select the secondary title and produce scanline and staggered speaker rectangles, including their emboss offset and opacity. A batch can end halfway through a row. The next call takes an absolute rectangle index so the pattern continues across the boundary.

[AppKit drawing](../videos/browser/Classic.h) uses one interpreter for both command streams. It measures fonts and system images, binds strings and artwork, applies clipping and draws paths. The host borrows space for 128 rectangles at a time and fills the resulting speaker path as a unit. [Receiver tests](../core/receiver_test.blood) exercise partial rows, termination and invalid spacing. [Control tests](../core/chrome_test.blood) cover action tags and symbol alignment.

## Shared subtitle appearance

[Caption painting](../core/captions.blood) returns weight, foreground and background color tokens and alignment alongside the geometry. The original 13-field output still supports geometry consumers. [Tests](../core/captions_test.blood) compare the entire prefix and both renderers' typography. [AppKit](../videos/playback/CaptionPiP.h) maps the tokens to system fonts and colors, measures the text and draws it into a view or an immutable cue image. The serial renderer caches a scaled image and blends it into the native sample buffer.

## Video frames and PiP source geometry

[Frame storage](../core/sources.blood) decides whether to reject dimensions, reuse an allocation or replace it. The 7680 by 4320 limit applies to direct decoder output. The adaptive bridge follows the size of each decoded image, including portrait sources. [Panel layout](../core/panels.blood) supplies a shared backdrop and determines how to fit the initial source. An unknown size preserves a reusable layer's last frame. A new caption bridge starts with the full source rectangle.

[The shared Core Video adapter](../videos/playback/FramePool.h) owns the IOSurface pixel buffer pool, cached video format and sample construction on each renderer's serial queue. It publishes dimensions only after allocation succeeds. The direct renderer reads libmpv dimensions once per fixed representation and uses the decoder clock. The adaptive bridge reads each incoming image's dimensions, checks Core Media format compatibility and preserves the item timestamp. AVKit supplies the PiP render size.

[Storage tests](../core/sources_test.blood) cover the limit and replacement rules. [Layout tests](../core/panels_test.blood) cover missing metadata and portrait video. [Mac tests](../tests/macos/PiPGeometry.m) exercise pool reuse, rejection, replacement, teardown and retention of a queued sample with an in-memory pixel buffer. Live playback exercises IOSurface allocation.

## Control and window settings

[Window defaults](../core/browser.blood) choose the window and navigation themes, title visibility, transparent title bar and scroll style. [Control behavior](../core/widgets.blood) supplies the search size and submission mode, normalized scrub range, seek timing, clock typography and playback hint fallback. [Player presentation](../core/panels.blood) specifies visibility on other desktops, above full-screen apps and during deactivation, plus background dragging. [The floating panel](../videos/playback/FloatingPlayer.h) inherits the main window's appearance and title bar treatment.

[AppKit bindings](../videos/ui/WindowControls.h) instantiate controls, map keyboard symbols and selectors, read the opt-in account preference and attach views. [Core tests](../core/interface_test.blood) assert the defaults. [Native tests](../tests/macos/VideoDetailsTests.m) construct search, slider and clock controls using fixture dictionaries and exercise an alternate seek range and continuous input. The visual comparisons cover the default configuration.

## Seek commands

[Transport input](../core/transport.blood) resolves absolute slider values and relative skips for both sample-based PiP delegates. Blood ignores play, pause, skip and resize callbacks from detached controllers, rejects invalid clocks and clamps skips at known durations. It clamps seeks before the beginning and formats libmpv timestamps with the same millisecond rounding as decoder startup. [Core tests](../core/transport_test.blood) cover rounding across a second boundary, negative offsets and out-of-range inputs. [Bridge tests](../tests/macos/PiPGeometry.m) check the serialized command and timestamp.

[The player adapter](../videos/playback/PlaybackController.h) dispatches the seek to the active backend. The direct adapter binds the timestamp to libmpv's absolute seek command. AVPlayer converts the returned seconds to CMTime and retains its asynchronous completion handler. Both delegates finish ignored skips immediately. [Delegate probes](../tests/macos/PiPGeometry.m) use inert players to exercise current, stale and detached commands and count completions.

[Window lifecycle](../core/lifecycle.blood) and periodic refresh share the same sample panel fit predicate. Only active direct or captioned samples request a fit. AppKit identifies the native panel and layers and applies the Blood transform. [Lifecycle tests](../core/lifecycle_test.blood) cover startup and resize with active and inactive panels.

## Extractor identity and automatic quality

[Watch requests](../core/catalog.blood) carry the requested video ID into the [result parser](../core/results.blood). Playback and creator resolution take only a matching row. Search and station requests preserve all valid rows, and Guide results include creator pairs in matching order. Blood chooses the launch or extraction failure message key. [The host](../videos/Native.m) runs the process, provides its byte stream and launch status, binds the returned dictionaries and preserves native launch errors.

[Resolution bindings](../core/options.blood) append an uncapped configuration after advertised levels to preserve the source indices. Loading, Source and Auto each have a real binding. Blood supplies the cap, peak bitrate and preferred buffer duration. [The AVFoundation adapter](../videos/playback/PlaybackController.h) applies the selected configuration directly. [Control layout](../videos/playback/PlayerLayout.h) uses the same clock weight as initial construction and takes the shade border color from the surface style.

[Result tests](../core/results_test.blood) cover mismatched IDs, missing rows, precision and creator alignment. [Menu tests](../core/options_test.blood) verify the loading placeholder and advertised indices. [Native tests](../tests/macos/VideoDetailsTests.m) check both extractor modes and selection of an advertised track followed by Auto.

## Display backpressure

[Render timing](../core/sources.blood) keeps allocation retries within 8 ms. Once the image is rendered, AVKit readiness is a separate wait with a 33.3 ms inline deadline and a 50 ms PiP deadline. The serial render queue checks readiness between short sleeps and stops waiting on shutdown. The requested sleep interval is bounded by the time remaining. OS scheduling may delay wakeup beyond that interval. A stalled display can still drop a sample at the deadline, and waiting can increase frame latency during contention.

[Timing tests](../core/sources_test.blood) cover each deadline, a partial sleep and cancellation. The native adapter continues to count failed allocations and samples rejected by the display. Both counters must remain unchanged during the measured playback interval.

## Typography

[Label and button specifications](../core/widgets.blood) use the same font weights as [drawing commands](../core/guide_paint.blood). [Guide layout](../core/listings.blood) resolves the fallback title size before serialization. Shelf title measurement and drawing share the same size and weight. Blood chooses the weight for the channel digits, receiver dial, symbols, clock, inspector paragraphs and playback captions. It also supplies duration alignment and opacity.

[AppKit](../videos/ui/Style.h) maps weight slots to system constants. [Classic](../videos/browser/Classic.h) constructs the font, falls back to a system face of the requested weight if the named font is unavailable, measures glyphs and applies attributed text. [Listing tests](../core/listings_test.blood) check fallback typography. [Drawing tests](../core/guide_paint_test.blood) check shelf title metrics and duration alignment.

## Playback order across browsing and playback

[The shelf projection](../core/page.blood) and [the Guide](../core/listings.blood) both return ordered source coordinates. The [Mac binding](../videos/Model.h) resolves those coordinates to retained dictionaries. AppKit tile creation no longer appends videos to the playback list. [Session policy](../core/session.blood) retains the selected ID sequence across page changes and supplies the matching handle source for navigation. Blood supplies the Saved and BoxSets preference keys used for both views.

[Projection tests](../core/feeds_test.blood) cover duplicate IDs and incomplete shelves. [Session tests](../core/session_test.blood) cover retaining the queue. [Bridge tests](../tests/macos/GuideTests.m) compare object identity and the resulting session IDs.

## Decoder handoff and redirect ownership

[Presentation policy](../core/panels.blood) selects the attachment and release command lists from observations of decoder activity, the surface parent and mini-window visibility. [Decoder opening](../core/sources.blood) uses the attached AVPlayer mute value when present and otherwise carries forward the session value. The Mac host applies the returned mute state after startup succeeds. [Engine tests](../core/engine_test.blood) check all combinations against the command lists.

[Redirect policy](../core/account.blood) rejects a scheme, host or fragment even if the path and state match. Foundation parses the request and compares the nonce locally. Only presence flags, method, path and field names cross into Blood. [Bridge tests](../tests/macos/VideoDetailsTests.m) cover synthetic redirects, mute state precedence and decoder selection.

## Account request binding

[Blood](../core/account_flow.blood) selects the fields for browser consent, code exchange and refresh. It specifies the source of each credential, whether to retain an existing refresh token and when to include the next subscriptions cursor. [The adapter](../videos/account/GoogleAccount.h) binds those names to native values and reports missing inputs before dispatch. The browser receives neither the verifier nor the client secret. Synthetic tests exercise request binding without enabling sign-in or contacting Google.

## Embedded windows and playback handoff

[Host selection](../core/lifecycle.blood) accepts one titled, matching non-panel window and rejects a second mount. AppKit snapshots the window handles and supplies three observations per window. It installs the configuration only after Blood returns a valid index into that same snapshot.

[Transport](../core/transport.blood) targets the current decoder for manual actions. A visibility restriction pauses both decoders during replacement. Lifting it never resumes playback automatically. [Live TV](../core/television.blood) chooses between stored channels and presets at installation, and requires both floating state and an active system panel to defer tuning. The adapter reads defaults, AVKit activity and control state, and applies the returned commands.

## Player composition and decoder binding

[HostPlan](../core/browser.blood) orders the root views, receiver, native video view, direct surface, control shades and overlays. It names the insertion anchors for startup and inline restoration after PiP. AppKit resolves those names against the same view registry used for layout and input.

[PlayerPresentation](../core/panels.blood) specifies aspect fit, backdrop opacity, custom controls and native PiP availability. The native adapter translates the sizing policy into AVFoundation gravity for the player, direct frames, caption bridge, system source and fallback panel. [The macOS Blood bridge](../videos/model.blood) selects VideoToolbox copy mode for libmpv. [SourceFields](../core/sources.blood) names the only nested header binding, from User-Agent to the decoder's ua field. Foundation canonicalizes URLs and binds the specified fields. The adapter test checks that an unrelated cookie does not reach decoder options.

## Engine retirement and host command order

[Engine reset](../core/engine.blood) clears the source index, decoder opening intent, timing, pause and first-frame state together. A negative index rejects player events until a new source starts. This guards the gap between teardown and the next source. It does not identify asynchronous callbacks once the next player is active. The existing generation and object checks still apply there. The adapter releases its source handles on command and mirrors the returned started bit for the overlay and evaluation harness.

[Window bindings](../core/lifecycle.blood) expand the session effects for initial loading, inspector dismissal, inline restoration, mini-player captions and final release. Both video opening and window callbacks use this sequence. A deferred opening retains the request without pausing or resetting the active decoder. On stop, Blood clears the background preference for this viewing session, resets the engine and audio selection, then releases the current video and queue handles. The adapter executes each command in order.


## Cached Live TV rotation

[The tuner](../core/television.blood) supplies a video ID to avoid only on a wrap of the current lineup. Returning to a cached channel starts a fresh shuffle. [Rotation planning](../core/catalog.blood) filters raw extractor objects when first received. Cached decks are already filtered and unique, so they pass only ordered IDs to Blood. The returned indices refer to the current native array. The host supplies bounded random draws and binds the resulting indices to playback handles.

## Fullscreen controls and system PiP preference

[Control groups](../core/interface.blood) identify which controls hold the overlay open while tracking and which views form the two shade hit regions. AppKit observes highlights, converts coordinates and updates those views. [Window events](../core/lifecycle.blood) decide whether a preference request can change the next PiP mode. A preference toggle leaves the active panel, its owner and its media generation unchanged. The host binds the returned check state to the menu and user defaults.

## Classic button rendering

[Blood button surfaces](../core/chrome.blood) define the toolbar and topic ramps, foregrounds, radii and edges. [Portable controls](../desktop/portable/chrome.blood) use the two outer stops supported by the Blood UI gradient. The Mac renderer retains all four stops. A single AppKit button adapter measures guide text, observes input state, and draws the paint stream from [the layout bridge](../videos/layout.blood). AppKit still supplies native font metrics, focus, event delivery, and symbol drawing.

The macOS parity run for source fingerprint `a3c70a60dd3d80af95c565e3c48f794b45a323676e06147ff2de958b2ca7252a` passed nine Classic comparisons and all 16 live scenarios in one run. The previous run of that source exited 104 during system PiP resizing. The successful rerun does not establish the cause of the intermittent exit. The comparisons cover the Mac renderer. Windows and Linux compiler IR checks do not exercise native window creation, playback, or rendering on those systems.

## Live TV and local shuffle

The [portable receiver](../desktop/portable/receiver.blood) uses the same [station session](../core/television.blood), [channel controls](../core/interface.blood), feed editor model and recorded-video filter as macOS. It owns an independent worker for tuning, so a keyword search or a guide fetch cannot replace a pending channel request. The receiver verifies the request token before projecting rows. Channels persist separately from home topics. Shuffle still snapshots visible results without changing the saved channel list.

The Mac adapter binds the shared menu to NSMenu, shows the native sheet, schedules the helper, retains video handles and plays through the existing AVKit and mpv paths. The portable adapter stores typed rows and controls a separate mpv window. Its tests cover stale and late station replies, cache reuse, feed selection and editing, first playback, rollover and failure handling on a Mac host. The Windows and Linux builds were checked through IR emission. Their GUI, playback and floating-window behavior still need runtime verification on each OS.

### Shared video inspector

Blood validates the watch ID and builds About and public comment rows. AppKit owns scrolling, localized count and date formatting and task cancellation. The portable client uses a background worker and discards stale replies after dismissal or retuning. It uses decimal counts and ISO dates. The worker can finish after dismissal. Portable scene tests and Windows and Linux compiler checks do not establish runtime parity on those systems.

### Controller method bindings

The Mac Blood adapter maps 38 scoped commands from the shared plans to 28 fixed, synchronous Tube methods. The Objective-C host invokes only argument-free void methods from that table. Commands carrying native objects or parameters still run in their owning controllers. The method lookup stays outside the libmpv frame callback. These bindings are Mac-specific and do not establish Windows or Linux playback parity.
