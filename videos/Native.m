#import <Cocoa/Cocoa.h>
#import <AVKit/AVKit.h>
#import <AVFoundation/AVFoundation.h>

#include "Core.h"
static NSString *appName;
static NSDictionary *browserModel, *playerStyle, *windowDefaults, *preferenceKeys;
static NSInteger limit;
bool bt_feature_enabled(const uint8_t *key, size_t length) {
    NSString *name=[[NSString alloc] initWithBytes:key length:length encoding:NSUTF8StringEncoding];
    return [NSUserDefaults.standardUserDefaults boolForKey:name];
}
static NSDictionary *browserConfiguration(const uint8_t *data, size_t size) {
    return [NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:data length:size] options:0 error:nil];
}
static void installConfiguration(const char *name, NSDictionary *model) {
    browserModel = model;
    windowDefaults=browserModel[@"window"];
    appName = name ? @(name) : windowDefaults[@"title"];
    preferenceKeys=windowDefaults[@"keys"];
    limit=[windowDefaults[@"resultLimit"] integerValue];
    playerStyle=browserModel[@"controls"][@"player"];
    NSCAssert([browserModel[@"tabs"] count] && [browserModel[@"topics"] count], @"Missing browser model");
}
static void configureBrowser(const char *name, const uint8_t *data, size_t size, int64_t count) {
    installConfiguration(name,browserConfiguration(data,size));
}
static NSString *BTResourceURL(NSString *key, enum BTResource kind) {
    if (![key isKindOfClass:NSString.class]) return nil;
    NSData *data = [key dataUsingEncoding:NSUTF8StringEncoding];
    uint8_t output[128];
    size_t length = bt_resource(data.bytes,data.length,kind,output,sizeof output);
    if (!length || length > sizeof output) return nil;
    return [[NSString alloc] initWithBytes:output length:length encoding:NSUTF8StringEncoding];
}
static NSString *string(id x) {
    return [x isKindOfClass:NSString.class] ? x : @"";
}
#import "Model.h"
#import "playback/Media.h"
// Start setup off the UI thread. Concurrent requests share one verified path.
static dispatch_group_t helperSetup;
static NSURL *helperURL;
static void BTPrepareHelper(void) {
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        helperSetup = dispatch_group_create();
        dispatch_group_async(helperSetup, dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
            NSTask *setup = [NSTask new];
            setup.executableURL = [NSURL fileURLWithPath:@"/bin/sh"];
            NSString *script = [NSBundle.mainBundle pathForResource:@"helper" ofType:@"sh"];
            if (!script) return;
            setup.arguments = @[script];
            setup.standardOutput = [NSPipe pipe];
            if (![setup launchAndReturnError:nil]) return;
            NSData *output = [[setup.standardOutput fileHandleForReading] readDataToEndOfFile];
            [setup waitUntilExit];
            NSString *path = [[[NSString alloc] initWithData:output encoding:NSUTF8StringEncoding]
                stringByTrimmingCharactersInSet:NSCharacterSet.newlineCharacterSet];
            if (!setup.terminationStatus && path.isAbsolutePath) helperURL = [NSURL fileURLWithPath:path];
            else dispatch_async(dispatch_get_main_queue(), ^{
                NSAlert *alert = [NSAlert new];
                alert.messageText = @"Couldn’t install the video helper";
                alert.informativeText = @"Check your connection to GitHub and restart BloodTube to retry.";
                [alert runModal];
            });
        });
    });
}
static NSTask *BTLaunchExtractor(NSDictionary *request, NSError **error) {
    if (![request[@"args"] count]) return nil;
    NSTask *task = [NSTask new];
    BTPrepareHelper();
    dispatch_group_wait(helperSetup, DISPATCH_TIME_FOREVER);
    task.executableURL = helperURL;
    task.arguments = request[@"args"];
    task.standardInput = task.standardError = NSFileHandle.fileHandleWithNullDevice;
    task.standardOutput = [NSPipe pipe];
    if (!task.executableURL || ![task launchAndReturnError:error]) return nil;
    __weak NSTask *weakTask = task;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,[request[@"seconds"] longLongValue] * NSEC_PER_SEC),
                   dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
        NSTask *running = weakTask;
        if (running.running) [running terminate];
    });
    return task;
}

static NSData *BTReadExtractor(NSTask *task) {
    NSPipe *pipe = task.standardOutput;
    NSData *data = pipe.fileHandleForReading.readDataToEndOfFile;
    [task waitUntilExit];
    return data;
}

static NSDictionary *BTExtractorReply(NSData *data, NSString *expected, BOOL collect, BOOL launched) {
    NSData *key=[expected dataUsingEncoding:NSUTF8StringEncoding];
    const uint8_t empty=0;
    return BTDecode(data.length,^(uint8_t *out,size_t length){
        return bt_results(data.bytes ?: &empty,data.length,key.bytes ?: &empty,key.length,collect,launched,out,length);
    });
}

static void resolve(NSDictionary *request, BOOL collect, void (^done)(NSDictionary *, NSString *)) {
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSError *error = nil;
        NSTask *task = BTLaunchExtractor(request,&error);
        NSDictionary *reply=BTExtractorReply(task ? BTReadExtractor(task) : nil,request[@"expected"],collect,task!=nil);
        NSString *message=error.localizedDescription ?: request[reply[@"message"] ?: @"failure"];
        dispatch_async(dispatch_get_main_queue(), ^{
            done(reply,message);
        });
    });
}
#import <QuartzCore/QuartzCore.h>
#import "ui/Style.h"
@interface BTArtDownload : NSObject
@property(nonatomic,strong) NSURLSessionDataTask *task;
@property(nonatomic,strong) NSHashTable<NSView<BTArtwork> *> *targets;
@end
@implementation BTArtDownload
@end
#import "playback/Language.h"
#import "playback/CaptionPiP.h"
#import "playback/MPV.h" // Active playback scheduling and sample buffers

#import "account/GoogleAccount.h"
#import "browser/VideoDetails.h"
#import "browser/Guide.h"
#import "browser/Classic.h"
#import "live/LiveTV.h"
#import "playback/Subtitles.h"
@interface Tube : NSObject <NSTextFieldDelegate, NSApplicationDelegate, NSWindowDelegate, AVPlayerViewPictureInPictureDelegate,
                            AVPictureInPictureControllerDelegate> {
    NSWindow *window;
    BOOL cinema;
    NSView *topShade, *bottomShade;
    NSArray<NSView *> *tvHUD, *shadeViews;
    NSArray<NSControl *> *overlayPins;
    BOOL hudFaded;
    NSArray<NSView *> *chromeViews, *windowViews, *deckViews;
    NSArray<ClassicKey *> *compactKeys;
    id inputMonitor;
    NSTimer *captionClock, *controlsClock;
    CFTimeInterval lastInput;
    Canvas *root, *nav, *page;
    NowPlayingView *player;
    NSScrollView *browse;
    NSSearchField *search;
    AVPlayerView *screen;
    BTMovie *movie;
    NSDictionary<NSString *, NSView *> *controlViews;
    NSView *surface;
    ClassicKey *transport, *muteKey, *pipKey, *fullScreen;
    NSSlider *timeline;
    NSTextField *elapsed;
    BOOL videoMuted;
    int64_t playerStatus[BTStatusFields];
    double engineState[BTEngineFields];
    AVPictureInPictureController *floating;
    AVPlayerLayer *source;
    NSPanel *mini;
    AVPlayerLayer *miniLayer;
    NSDictionary<NSString *, NSButton *> *miniButtons;
    CGFloat miniAspect;
    NSButton *account, *searchGo;
    NSString *termsLabel;
    NSArray *topicChoices, *catalog;
    NSTextField *customTopics;
    NSPanel *preferences;
    NSTextField *topicStatus;
    NSButton *topicDone;
    NSArray *queue, *liveDeck;
    NSDictionary *queuePlan;
    NSInteger liveTopic, liveSlot, liveFailures;
    BOOL liveRunning;
    BTStationID *stationID;
    BTSubtitles *subtitles, *miniCaptions;
    BTCaptionBridge *captionBridge;
    uint64_t captionState[BTCaptionFields];
    ClassicKey *ccKey;
    BTTelevision *tv;
    NSArray *tvChannels;
    NSDictionary *stationState;
    NSMutableDictionary *tvLineups;
    NSDictionary *windowSession;
    NSString *liveError;
    NSButton *browseKey;
    NSDictionary *pendingVideo;
    BTQuality *quality;
    BTAudioMenu *audioMenu;
    NSTextField *headline, *detail;
    NSButton *save, *heroSave, *detailsKey;
    NSCache *images;
    NSArray *rows, *candidates, *sections, *queries, *shelves;
    NSDictionary *browseProgress;
    NSArray<NSNumber *> *finished;
    NSMutableArray *groups;
    NSDictionary *current, *hero, *metadata, *mediaPlan;
    ClassicBar *tabBar;
    NSInteger section, request;
    NSTextField *guideClock; // Local time in the guide display
    int64_t guideSession[BTGuideFields];
    NSInteger guideRow, guideColumn; // Last rendered selection
    NSMutableArray<NSArray *> *stations;
    NSArray<NSString *> *stationTopics, *tuning;
    NSMutableDictionary<NSString *,BTArtDownload *> *downloads;
    BOOL started, pip;
    NSButton *background;
    NSString *channelName;
    ClassicKey *playerAuthor;
    NSArray *backStack;
    NSDictionary *historyState, *resultHandles;
    NSButton *backKey, *historyKey;
    NSDictionary *channelCover;
}
@end
static NSArray *BTVisibilityEvents(void) {
    return @[ NSApplicationWillResignActiveNotification, NSApplicationDidBecomeActiveNotification,
              NSApplicationWillHideNotification, NSApplicationDidUnhideNotification,
              NSWindowWillMiniaturizeNotification, NSWindowDidDeminiaturizeNotification ];
}
// Only the fixed Blood binding table supplies selectors. Commands that
// require native arguments fall through to their owning adapter.
static BOOL BTRunHostMethod(Tube *host, NSString *scope, NSString *operation) {
    NSData *key=[[NSString stringWithFormat:@"%@.%@",scope,operation] dataUsingEncoding:NSUTF8StringEncoding];
    uint8_t name[64];
    size_t n=bt_host_method(key.bytes,key.length,name,sizeof name);
    if(!n || n>sizeof name)return NO;
    SEL action=NSSelectorFromString([[NSString alloc] initWithBytes:name length:n encoding:NSUTF8StringEncoding]);
    void (*invoke)(id,SEL)=(void (*)(id,SEL))[host methodForSelector:action];
    invoke(host,action);
    return YES;
}
@implementation Tube
- (NSDictionary *)sectionPolicy {
    return browserModel[@"sections"][section];
}
#import "browser/GuideController.h"
#import "playback/Fullscreen.h"
#import "playback/FloatingPlayer.h"
#import "browser/ClassicController.h"
#import "live/LiveController.h"
#import "browser/BrowseController.h"
#import "playback/PictureInPicture.h"
#import "playback/PlaybackController.h"
#import "playback/PlayerLayout.h"
#import "ui/WindowControls.h"

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
    return [windowDefaults[@"terminateOnClose"] boolValue];
}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    [self installInterface];
}
- (void)installInterface {
    BTPrepareHelper();
    downloads = [NSMutableDictionary dictionary];
    images = [NSCache new];
    images.countLimit = [windowDefaults[@"artworkLimit"] unsignedIntegerValue];
    NSDictionary *controls=browserModel[@"controls"], *host=browserModel[@"host"];
    for(NSString *op in host[@"startup"]){
        if(BTRunHostMethod(self,@"startup",op))continue;
        if([op isEqual:@"embed"])[self buildWindow:YES];
        else if([op isEqual:@"create"])[self buildWindow:NO];
        else if([op isEqual:@"controls"])controlViews=[self mountControls:controls];
        else if([op isEqual:@"initial"]){[self engine:BTResetEngine];[self presentControls:op];}
        else if([op isEqual:@"audio"])[audioMenu reset];
        else if([op isEqual:@"captions"]){subtitles.button=ccKey;[subtitles prepare:nil];}
        else if([op isEqual:@"bindings"])[self bindControls:controls[@"groups"] views:controlViews];
        else if([op isEqual:@"overlays"]){
            for(NSString *key in host[@"overlays"])
                [player addSubview:controlViews[key] positioned:NSWindowBelow relativeTo:controlViews[host[@"overlayAnchor"]]];
        }else if([op isEqual:@"ownClock"])[self startClocks:host];
        else NSCAssert(NO,@"Unknown startup operation %@",op);
    }
}
- (NSMenu *)menuFor:(NSArray *)items title:(NSString *)title {
    NSMenu *menu=[[NSMenu alloc] initWithTitle:title];
    for(NSDictionary *command in items){
        if([command[@"action"] isEqual:@"separator"]){[menu addItem:NSMenuItem.separatorItem];continue;}
        SEL action=BTSelector(command[@"action"]);
        NSMenuItem *item=[menu addItemWithTitle:command[@"title"] action:action keyEquivalent:command[@"shortcut"]];
        if([self respondsToSelector:action])item.target=self;
        item.tag=[command[@"tag"] integerValue];
        item.representedObject=preferenceKeys[command[@"preference"]];
        item.state=item.representedObject ? [NSUserDefaults.standardUserDefaults boolForKey:item.representedObject] : [command[@"selected"] boolValue];
    }
    return menu;
}
- (void)installMenus {
    NSApp.mainMenu = [NSMenu new];
    for(NSDictionary *group in browserModel[@"controls"][@"menus"]){
        NSMenu *menu=[self menuFor:group[@"items"] title:group[@"title"]];
        [NSApp.mainMenu addItemWithTitle:menu.title action:nil keyEquivalent:@""].submenu=menu;
    }
}
- (void)mountInWindow:(NSWindow *)host {
    window = host;
    window.styleMask &= ~NSWindowStyleMaskFullSizeContentView;
    // Keep ui.app's window and application delegates. Native controllers
    // subscribe only to the lifecycle events their media layers need.
    [self installInterface];
}
- (void)buildWindow:(BOOL)embedded {
    NSSize size=NSMakeSize([windowDefaults[@"width"] doubleValue],[windowDefaults[@"height"] doubleValue]);
    if (embedded) [window setContentSize:size];
    else window = [[NSWindow alloc] initWithContentRect:(NSRect){NSZeroPoint,size}
                                            styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|
                                                      NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable
                                            backing:NSBackingStoreBuffered defer:NO];
    window.title = appName;
    window.releasedWhenClosed = NO;
    window.minSize = NSMakeSize([windowDefaults[@"minimumWidth"] doubleValue],[windowDefaults[@"minimumHeight"] doubleValue]);
    window.appearance = BTAppearance(windowDefaults[@"darkWindow"]);
    window.backgroundColor = BTColor([windowDefaults[@"ink"] integerValue],1);
    window.titlebarAppearsTransparent = [windowDefaults[@"transparentTitlebar"] boolValue];
    window.titleVisibility = [windowDefaults[@"showTitle"] boolValue] ? NSWindowTitleVisible : NSWindowTitleHidden;
    root = [[Canvas alloc] initWithFrame:window.contentView.bounds];
    if (embedded) {
        root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [window.contentView addSubview:root positioned:NSWindowAbove relativeTo:nil];
    } else window.contentView = root;
}
- (void)installNavigation {
    nav = [ClassicBar new];
    nav.appearance = BTAppearance(windowDefaults[@"darkNavigation"]);
    tabBar = [ClassicBar new];
    tabBar.bottom = YES;
    sections = [self mountKeys:browserModel[@"tabs"] in:tabBar video:nil values:nil frames:NULL];
}
#define OBSERVE(event, method, source) [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(method:) name:event object:source]
- (void)observeHost {
    OBSERVE(NSWindowDidResizeNotification, windowDidResize, window);
    OBSERVE(NSWindowDidResizeNotification, systemPanelResized, nil);
    OBSERVE(NSWindowDidEnterFullScreenNotification, windowDidEnterFullScreen, window);
    OBSERVE(NSWindowDidExitFullScreenNotification, windowDidExitFullScreen, window);
    OBSERVE(NSWindowWillCloseNotification, windowWillClose, window);
}
- (void)observePlayback {
    for (NSNotificationName name in BTVisibilityEvents()) OBSERVE(name, visibilityChanged, nil);
    OBSERVE(AVPlayerItemDidPlayToEndTimeNotification, stationEnded, nil);
    OBSERVE(AVPlayerItemFailedToPlayToEndTimeNotification, stationEnded, nil);
    OBSERVE(@"BTBrowseChannel", openChannel, nil);
    OBSERVE(@"BTVideoDetailsLayoutChanged", detailsChanged, window);
}
#undef OBSERVE
- (void)installBrowser {
    catalog = browserModel[@"topics"];
    browse = [NSScrollView new];
    browse.drawsBackground = YES;
    browse.backgroundColor = GColor([windowDefaults[@"paperColor"] unsignedIntValue]);
    browse.hasVerticalScroller = [windowDefaults[@"verticalScroll"] boolValue];
    browse.scrollerStyle = [windowDefaults[@"overlayScroll"] boolValue] ? NSScrollerStyleOverlay : NSScrollerStyleLegacy;
    page = [Canvas new];
    browse.documentView = page;
}
- (void)installPlayer {
    player = [NowPlayingView new];
    screen = [AVPlayerView new];
    screen.controlsStyle = [playerStyle[@"nativeControls"] boolValue] ? AVPlayerViewControlsStyleDefault : AVPlayerViewControlsStyleNone;
    screen.videoGravity = BTVideoGravity();
    surface = [NSView new];
    surface.wantsLayer = YES;
    surface.layer.backgroundColor = BTBackdrop([playerStyle[@"videoAlpha"] doubleValue]).CGColor;
    surface.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    topShade = [NSView new];
    bottomShade = [NSView new];
    screen.allowsPictureInPicturePlayback = [playerStyle[@"allowPicture"] boolValue];
    screen.pictureInPictureDelegate = self;
    player.wantsLayer = YES;
    source = [AVPlayerLayer layer];
    source.frame = BTBounds(playerStyle[@"source"]);
    [player.layer insertSublayer:source atIndex:0];
    subtitles = [BTSubtitles new];
    stationID = [BTStationID new];
    stationID.wantsLayer = YES;
}
- (void)startClocks:(NSDictionary *)host {
    window.delegate=self;
    __weak Tube *owner=self;
    captionClock=[NSTimer scheduledTimerWithTimeInterval:[host[@"captionMS"] doubleValue]/1000 repeats:YES block:^(NSTimer *timer){[owner syncCaptions];}];
    controlsClock=[NSTimer scheduledTimerWithTimeInterval:[host[@"controlsMS"] doubleValue]/1000 repeats:YES block:^(NSTimer *timer){[owner tick];}];
}
- (void)showInitialWindow {
    [self homeEvent:@"launch" selected:nil text:nil];
}
- (void)presentWindow {
    [window center];
    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [window makeFirstResponder:nil];
}
@end
static Tube *mounted;
static bool mountDesktop(Class controller, const uint8_t *data, size_t size) {
    @autoreleasepool {
        NSDictionary *model=browserConfiguration(data,size);
        NSArray<NSWindow *> *windows=NSApp.windows;
        NSMutableData *facts=[NSMutableData dataWithCapacity:3*windows.count];
        for (NSWindow *candidate in windows) {
            uint8_t row[] = { !!(candidate.styleMask & NSWindowStyleMaskTitled),
                [candidate isKindOfClass:NSPanel.class], [candidate.title isEqual:model[@"window"][@"title"]] };
            [facts appendBytes:row length:sizeof row];
        }
        const uint8_t empty=0;
        int64_t index=bt_host_window(mounted!=nil,facts.bytes ?: &empty,facts.length);
        if (index<0 || (NSUInteger)index>=windows.count) return false;
        NSWindow *host=windows[index];
        installConfiguration(NULL,model);
        if (controller == Tube.class)
            [NSUserDefaults.standardUserDefaults registerDefaults:@{preferenceKeys[@"picture"]:browserModel[@"system_pip"]}];
        mounted = [controller new];
        [mounted mountInWindow:host];
        return true;
    }
}
void bt_update(bool controls) {
    @autoreleasepool {
        [mounted syncCaptions];
        if (controls) [mounted tick];
    }
}
void bt_unmount(void) {
    @autoreleasepool {
        [mounted windowEvent:@"close" channel:0];
        mounted = nil;
    }
}
bool bt_mount(const uint8_t *data, size_t size) {
    return mountDesktop(Tube.class, data, size);
}
void launch(const char *name, const uint8_t *data, size_t size, int64_t count) {
    @autoreleasepool {
        configureBrowser(name, data, size, count);
        [NSUserDefaults.standardUserDefaults registerDefaults:@{preferenceKeys[@"picture"]:browserModel[@"system_pip"]}];
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) Tube *app = [Tube new];
        NSApp.delegate = app;
        [NSApp run];
    }
}
