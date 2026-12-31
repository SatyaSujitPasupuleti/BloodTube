// Compiled only in the Classic and Desktop eval bundles. Subclass the current application instead of
// shipping automation and test fixtures in the user-facing executable.
#define bt_mount applicationMount
#define launch applicationLaunch
#import "Application.m"
#undef launch
#undef bt_mount
#import "Space.h"

@interface Evaluation : Tube {
    NSMutableDictionary *library;
    NSString *scenario;
    NSInteger space, phase;
    double warmup, begin;
    NSInteger low, high;
}
@end
// Verify the composited video in panel coordinates, independently of source size.
// Resize towards the interior of the screen. Growing a bottom-left panel
// about its top-right corner can push the requested frame off the display.
static NSRect resizedPicture(NSWindow *panel) {
    NSRect current = panel.frame, screen = panel.screen.visibleFrame;
    CGFloat ratio = 16.0 / 9.0;
    CGFloat low = MAX(320, MAX(panel.minSize.width, panel.minSize.height * ratio));
    CGFloat high = MIN(640, MIN(panel.maxSize.width, panel.maxSize.height * ratio));
    high = MIN(high, MIN(NSWidth(screen), NSHeight(screen) * ratio));
    if (high <= low || NSIsEmptyRect(screen)) exit(104);
    CGFloat width = NSWidth(current) - low > high - NSWidth(current) ? low : high;
    CGFloat height = width / ratio;
    CGFloat x = NSMidX(current) < NSMidX(screen) ? NSMinX(current) : NSMaxX(current) - width;
    CGFloat y = NSMidY(current) < NSMidY(screen) ? NSMinY(current) : NSMaxY(current) - height;
    return NSMakeRect(MAX(NSMinX(screen), MIN(x,NSMaxX(screen)-width)),
                      MAX(NSMinY(screen), MIN(y,NSMaxY(screen)-height)),width,height);
}
static void checkSystemFrame(NSWindow *panel) {
    CALayer *base = panel.contentView.layer;
    for (CALayer *wrapper in base.sublayers)
    for (CALayer *host in wrapper.sublayers)
    for (CALayer *video in host.sublayers) {
        if (![NSStringFromClass(video.class) isEqual:@"AVSampleBufferDisplayLayerVideoContainerLayer"]) continue;
        CALayer *image = video.sublayers.firstObject;
        CGRect actual = [image convertRect:image.bounds toLayer:base];
        CGRect expected = AVMakeRectWithAspectRatioInsideRect(CGSizeMake(16,9), base.bounds);
        if (!image || !CGRectContainsRect(video.bounds,image.frame) || CGRectIsEmpty(actual) || fabs(actual.origin.x-expected.origin.x)>1 ||
            fabs(actual.origin.y-expected.origin.y)>1 || fabs(actual.size.width-expected.size.width)>1 ||
            fabs(actual.size.height-expected.size.height)>1) {
            NSLog(@"PiP image %@ expected %@",NSStringFromRect(actual),NSStringFromRect(expected));
            exit(102);
        }
        return;
    }
    exit(103);
}
@implementation Evaluation
#import "Navigation.h"
#import "Resize.h"
#import "Visual.h"
- (void)bringPlayerForward {
}
- (void)presentMini {
    mini.collectionBehavior = NSWindowCollectionBehaviorManaged;
    placeEvalWindow(mini, space);
}
- (BOOL)canPlay {
    return YES;
}
- (NSArray *)library:(NSString *)key {
    return library[key] ?: @[];
}
- (void)storeLibrary:(NSArray *)items key:(NSString *)key {
    library[key] = [items copy];
}
- (void)showInitialWindow {
    library = [NSMutableDictionary dictionary];
    scenario = NSProcessInfo.processInfo.arguments.lastObject;
    space = [NSProcessInfo.processInfo.environment[@"BT_EVAL_SPACE"] integerValue];
    if (space <= 0)
        exit(35);
    BOOL desktop = NSProcessInfo.processInfo.environment[@"BT_EVAL_DESKTOP"] != nil;
    if (desktop && (window.delegate == self || root.superview != window.contentView)) exit(92);
    if (desktop != [browserModel[@"system_pip"] boolValue] || sections.count != 6 ||
        ![sections[0] isKindOfClass:ClassicKey.class] || catalog.count != 12 ||
        screen.superview != player || surface.superview != player) exit(93);
    // Check Foundation serialization and the Blood decoder before contacting YouTube.
    NSDictionary *probe = BTMediaPlan(@{@"formats":@[
        @{@"url":@"https://fixture.googlevideo.com/video", @"height":@720, @"tbr":@1200,
          @"protocol":@"https", @"ext":@"mp4", @"vcodec":@"avc1", @"acodec":@"mp4a"}
    ]}, YES);
    if ([probe[@"streams"] count] != 1) exit(105);
    [window center];
    window.collectionBehavior = NSWindowCollectionBehaviorManaged;
    window.alphaValue = 0;
    // Let AppKit finish the accessory activation-policy transition before
    // assigning the hidden host window to its evaluation desktop.
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 250 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        [self beginEvaluation];
    });
}
- (void)beginEvaluation {
    placeEvalWindow(window, space);
    videoMuted = YES;
    if ([scenario isEqual:@"visual"]) [self visualFixtures];
    BOOL nativeHD = [scenario isEqual:@"pip1080"];
    BOOL system = nativeHD || [scenario isEqual:@"pip"];
    NSInteger height = nativeHD ? 1080 : system || [scenario isEqual:@"resize4k"] ? 2160
                       : ([scenario isEqual:@"resize"] || [scenario isEqual:@"language"])
                           ? 1080
                           : scenario.integerValue;
    [NSUserDefaults.standardUserDefaults registerDefaults:@{
        @"QualityLimit" : @(height),
        @"SystemPictureInPicture" : @(system),
        @"TVChannels" : [self tvPresets]
    }];
    if ([scenario isEqual:@"browse"]) {
        search.stringValue = @"Big Buck Bunny 4K";
        [self submit:nil];
    } else if ([scenario isEqual:@"clicks"] || [scenario isEqual:@"home"] || [scenario isEqual:@"guide"]) {
        [self applyTopics:@[ @"Cooking", @"Science", @"woodworking" ]];
        if ([scenario isEqual:@"guide"])
            [self load:5];
    } else if ([scenario isEqual:@"live"]) {
        if (account || tvChannels.count != 6 ||
            ![BTValues(bt_finish_feeds, @{@"mode":@"add", @"text":@"Space, space, Art", @"stored":@[@"Space"], @"selected":@[], @"editing":@YES}, YES)[@"names"] isEqual:@[ @"Space", @"Art" ]])
            exit(71);
        [self navigate:sections.lastObject];
    } else {
        NSString *video =
            ([scenario isEqual:@"resize"] || [scenario isEqual:@"language"]) ? @"hUYP14z7zOQ" : @"aqz-KE-bpKQ";
        [self play:@{@"id" : video, @"title" : @"Public playback fixture"}];
    }
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 65 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        exit(91);
    });
}
- (void)sample:(double)t height:(NSInteger)h {
    double now = CACurrentMediaTime();
    if (!warmup)
        warmup = now;
    if (now - warmup < 7)
        return;
    if (!begin) {
        begin = now;
        low = high = h;
    }
    low = MIN(low, h);
    high = MAX(high, h);
    if (now > begin && now - begin < 11)
        return;
    CMVideoDimensions target = movie ? movie.pipSize : captionBridge.pipSize;
    NSDictionary *event = @{
        @"pip_width" : @(target.width),
        @"pip_height" : @(target.height),
        @"space" : @(space),
        @"active_space" : @(window.onActiveSpace),
        @"engine" : h ? (movie ? @"libmpv" : @"AVPlayer") : scenario,
        @"time" : @(t),
        @"min_h" : @(low),
        @"max_h" : @(high),
        @"decoder_drops" : @([movie value:"decoder-frame-drop-count"]),
        @"pool_misses" : @(movie.poolMisses),
        @"backpressure" : @(movie.backpressure),
        @"layer_width" : @(movie.display.bounds.size.width),
        @"layer_height" : @(movie.display.bounds.size.height),
        @"buffer_width" : @(movie.bufferWidth),
        @"buffer_height" : @(movie.bufferHeight),
        @"frames" : @(movie.frames),
        @"drops" : @([movie value:"frame-drop-count"]),
        @"audio_hz" : @([movie value:"audio-params/samplerate"]),
        @"width" : @(movie ? movie.renderedWidth : screen.player.currentItem.presentationSize.width),
        @"display" : @(movie.display.status),
        @"results" : @(rows.count),
        @"pip" : @(floating.pictureInPictureActive)
    };
    NSData *data = [NSJSONSerialization dataWithJSONObject:event options:0 error:nil];
    fprintf(stderr, "BTMEASURE %s\n",
            [[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding].UTF8String);
    if (now > begin)
        exit(0);
}
// Report only the handoff state. Never include signed URLs or viewing history.
- (void)advanceStation:(BOOL)failed {
    if (failed && [scenario isEqual:@"live"]) {
        fprintf(stderr, "Live handoff failed phase=%ld slot=%ld started=%d metadata=%d candidates=%lu item=%ld\n",
                (long)phase, (long)liveSlot, (int)started, metadata != nil,
                (unsigned long)candidates.count, (long)screen.player.currentItem.status);
    }
    [super advanceStation:failed];
}
- (void)checkLive:(double)t {
    if (liveError || !liveRunning || tv.hidden || tabBar.hidden)
        exit(72);
    if (phase == 0) {
        if (liveTopic || [NSSet setWithArray:[liveDeck valueForKey:@"id"]].count != liveDeck.count)
            exit(73);
        phase++;
        [(NSButton *)tv.subviews[1] performClick:nil];
        return;
    }
    if (liveTopic != 1)
        exit(76);
    double duration = CMTimeGetSeconds(screen.player.currentItem.duration);
    if (phase == 1 && isfinite(duration) && duration > 2) {
        phase++;
        [screen.player seekToTime:CMTimeMakeWithSeconds(duration - 1, 600)
                  toleranceBefore:kCMTimeZero
                   toleranceAfter:kCMTimeZero];
    } else if (phase == 2 && liveSlot > 0 && t > 1) {
        if (liveFailures)
            exit(74);
        [(NSButton *)tv.subviews[0] performClick:nil];
        if (liveTopic || !liveDeck.count)
            exit(77);
        [self navigate:sections[2]];
        exit(player.hidden && !liveRunning && section == 1 ? 0 : 75);
    }
}
- (void)checkResize:(double)t height:(NSInteger)h {
    if (!phase) {
        if (h < ([scenario isEqual:@"resize4k"] ? 2160 : 1080))
            return;
        NSString *track = movie ? @"automatic_captions/en" : @"subtitles/en";
        if (!subtitles.tracks[track])
            exit(87);
        [subtitles selectTrack:track];
        phase++;
        return;
    }
    if (phase == 1 && subtitles.cues.count) {
        if (movie)
            [movie seek:254.5];
        phase++;
        return;
    }
    if (phase == 2 && subtitles.line.length && (!movie || t > 253)) {
        if (!NSEqualRects(subtitles.frame, screen.frame))
            exit(88);
        [self back:pipKey];
        phase++;
        return;
    }
    if (phase == 3)
        [self testMiniResize];
}
- (void)tick {
    if (!window.alphaValue) return;
    [super tick];
    if (window.onActiveSpace)
        exit(36);
    if ([scenario isEqual:@"clicks"]) {
        [self checkClicks];
        return;
    }
    if ([scenario isEqual:@"browse"] || [scenario isEqual:@"home"] || [scenario isEqual:@"guide"]) {
        if ([finished containsObject:@NO] || !rows.count)
            return;
        if ([scenario isEqual:@"guide"] && !phase) {
            if (tuning.count)
                return;
            [self testGuideNavigation];
            phase++;
        }
        if ([scenario isEqual:@"home"] && (!hero || groups.count != 3))
            exit(41);
        [self sample:0 height:0];
        return;
    }
    if (!started)
        return;
    double t = movie ? [movie value:"time-pos"] : CMTimeGetSeconds(screen.player.currentTime);
    NSInteger h = movie ? movie.renderedHeight : screen.player.currentItem.presentationSize.height;
    if ([scenario isEqual:@"language"]) {
        [self checkAudio:t height:h];
        return;
    }
    if ([scenario isEqual:@"live"]) {
        [self checkLive:t];
        return;
    }
    if ([scenario hasPrefix:@"resize"]) {
        [self checkResize:t height:h];
        return;
    }
    if ([scenario isEqual:@"fullscreen"]) {
        if (t > 2) {
            [self testFullscreenLayout];
            exit(0);
        }
        return;
    }
    if ([scenario isEqual:@"pip1080"] || [scenario isEqual:@"pip"]) {
        if (!phase && t > 3 && (movie || h == 1080)) {
            NSPoint point = [pipKey convertPoint:NSMakePoint(NSMidX(pipKey.bounds),NSMidY(pipKey.bounds)) toView:root.superview];
            if (!pipKey.enabled || [root hitTest:point] != pipKey) exit(101);
            phase = 1;
            [pipKey performClick:nil];
        }
        if (phase == 1 && floating.pictureInPictureActive && player.hidden) {
            phase = 2;
            [self layoutWindow];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
                for (NSWindow *panel in NSApp.windows) {
                    if (![NSStringFromClass(panel.class) isEqual:@"PIPPanel"]) continue;
                    checkSystemFrame(panel);
                    NSRect original = panel.frame;
                    NSRect target = resizedPicture(panel);
                    [panel setFrame:target display:YES];
                    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
                        checkSystemFrame(panel);
                        BOOL changed = fabs(NSWidth(panel.frame)-NSWidth(original))>10;
                        fprintf(stderr,"PiP width %.0f requested %.0f actual %.0f\n",
                                NSWidth(original), NSWidth(target), NSWidth(panel.frame));
                        [panel setFrame:original display:YES];
                        if (!changed) exit(104);
                        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{
                            checkSystemFrame(panel);
                        });
                    });
                    return;
                }
                exit(103);
            });
            search.stringValue = @"whale documentary";
            [self submit:nil];
        }
    }
    if ([scenario isEqual:@"pip1080"]) {
        if (phase == 2 && floating.pictureInPictureActive && rows.count && player.hidden) {
            if (!captionBridge || captionBridge.canvasWidth != 1920 || movie || mini.visible || h != 1080) exit(97);
            warmup = t;
            phase = 3;
        } else if (phase == 3 && t > warmup + 10) {
            if (!floating.pictureInPictureActive || !rows.count || window.onActiveSpace) exit(98);
            fprintf(stderr, "AVPlayer system PiP continued through search at 1080p (%d x %d)\n",
                    captionBridge.pipSize.width, captionBridge.pipSize.height);
            exit(0);
        }
        return;
    }
    [self sample:t height:h];
}
@end
bool bt_mount(const uint8_t *data, size_t size) {
    [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    return mountDesktop(Evaluation.class, data, size);
}
void launch(const char *name, const uint8_t *data, size_t size, int64_t count) {
    @autoreleasepool {
        configureBrowser(name, data, size, count);
        limit = count;
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
        __attribute__((objc_precise_lifetime)) Evaluation *app = [Evaluation new];
        NSApp.delegate = app;
        [NSApp run];
    }
}
