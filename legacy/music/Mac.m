#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>

extern int64_t step_index(int64_t, int64_t, int64_t);
static NSMutableArray *routes;
void route(const char *label,const char *symbol,const char *path) {
    @autoreleasepool {
        if (!routes) routes = [NSMutableArray array];
        [routes addObject:@[@(label),@(symbol),@(path)]];
    }
}

@interface Player : NSObject <NSApplicationDelegate, WKNavigationDelegate, WKUIDelegate> {
    NSWindow *window;
    WKWebView *web;
    NSSearchField *search;
    NSTextField *status;
    NSStackView *library;
    NSMutableArray *saved;
    NSString *name, *host, *prefix;
    NSColor *accent;
}
@end

@implementation Player
- (instancetype)initWithName:(NSString *)n host:(NSString *)h prefix:(NSString *)p {
    if ((self = [super init])) { name=n; host=h; prefix=p; }
    return self;
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app { return YES; }
- (NSButton *)button:(NSString *)label icon:(NSString *)symbol action:(SEL)action {
    NSButton *b=[NSButton buttonWithTitle:label target:self action:action];
    b.image=[NSImage imageWithSystemSymbolName:symbol accessibilityDescription:nil];
    b.imagePosition=label.length ? NSImageLeading : NSImageOnly;
    b.bordered=NO;
    b.font=[NSFont systemFontOfSize:14 weight:NSFontWeightMedium];
    b.contentTintColor=NSColor.labelColor;
    b.alignment=label.length ? NSTextAlignmentLeft : NSTextAlignmentCenter;
    b.lineBreakMode=NSLineBreakByTruncatingTail;
    [b.widthAnchor constraintEqualToConstant:label.length ? 182 : 34].active=YES;
    [b.heightAnchor constraintEqualToConstant:32].active=YES;
    return b;
}
- (void)load:(NSString *)path {
    NSURL *url=[NSURL URLWithString:[NSString stringWithFormat:@"https://%@%@",host,path]];
    if(url) [web loadRequest:[NSURLRequest requestWithURL:url]];
}
- (void)navigate:(NSButton *)sender { [self load:routes[sender.tag][2]]; }
- (void)find:(id)sender { [search selectText:nil]; }
- (void)submit:(id)sender {
    NSString *q=[search.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if(!q.length) return;
    NSURL *url=[NSURL URLWithString:q];
    if([url.scheme isEqual:@"https"] && ([url.host hasSuffix:@".youtube.com"] || [url.host isEqual:@"youtube.com"] || [url.host isEqual:@"youtu.be"])) {
        [web loadRequest:[NSURLRequest requestWithURL:url]];
    } else {
        [self load:[prefix stringByAppendingString:[q stringByAddingPercentEncodingWithAllowedCharacters:NSCharacterSet.alphanumericCharacterSet]]];
    }
    [window makeFirstResponder:web];
}
- (void)refresh {
    for(NSView *v in library.arrangedSubviews.copy) [v removeFromSuperview];
    if(!saved.count) [library addArrangedSubview:[NSTextField labelWithString:@"⌘D to save this page"]];
    NSInteger i=0;
    for(NSArray *item in saved) {
        NSButton *b=[self button:item[1] icon:@"bookmark" action:@selector(recall:)];
        b.tag=i++; b.toolTip=item[1];
        [library addArrangedSubview:b];
    }
}
- (void)recall:(id)sender {
    [web loadRequest:[NSURLRequest requestWithURL:[NSURL URLWithString:saved[[sender tag]][0]]]];
}
- (NSInteger)current { return [[saved valueForKey:@"firstObject"] indexOfObject:web.URL.absoluteString ?: @""]; }
- (void)bookmark:(id)sender {
    if(![web.URL.host hasSuffix:@".youtube.com"]) { NSBeep(); return; }
    NSInteger i=[self current];
    if(i==NSNotFound) [saved addObject:@[web.URL.absoluteString,web.title ?: name]];
    else [saved removeObjectAtIndex:i];
    [NSUserDefaults.standardUserDefaults setObject:saved forKey:@"Bookmarks"];
    [self refresh];
}
- (void)step:(id)sender {
    NSInteger i=[self current], d=[sender tag];
    if(i==NSNotFound) i=d>0 ? -1 : (NSInteger)saved.count;
    NSInteger next=step_index(i,saved.count,d);
    if(next<0) { NSBeep(); return; }
    [self recall:library.arrangedSubviews[next]];
}
- (void)control:(id)sender {
    NSString *cmd=@[@"v.paused?v.play():v.pause()",@"v.currentTime=Math.max(0,v.currentTime-5)",@"v.currentTime+=5",@"v.muted=!v.muted"][ [sender tag] ];
    NSString *script=[NSString stringWithFormat:@"(()=>{const v=document.querySelector('video,audio');if(!v)return false;%@;return true})()",cmd];
    [web evaluateJavaScript:script completionHandler:^(id result,NSError *error){
        if(![result boolValue]) self->status.stringValue=@"Open a video or track first";
    }];
}
- (void)browser:(id)sender { if(web.URL) [NSWorkspace.sharedWorkspace openURL:web.URL]; }
- (void)webView:(WKWebView *)view didFailProvisionalNavigation:(WKNavigation *)nav withError:(NSError *)error {
    if(error.code!=NSURLErrorCancelled) status.stringValue=error.localizedDescription;
}
- (WKWebView *)webView:(WKWebView *)view createWebViewWithConfiguration:(WKWebViewConfiguration *)config forNavigationAction:(WKNavigationAction *)action windowFeatures:(WKWindowFeatures *)features {
    if(!action.targetFrame && [action.request.URL.scheme isEqual:@"https"]) [NSWorkspace.sharedWorkspace openURL:action.request.URL];
    return nil;
}
- (void)menus {
    NSApp.mainMenu=[NSMenu new];
    for(NSArray *group in @[
        @[name,@[@"Quit",@"terminate:",@"q"]],
        @[@"Edit",@[@"Undo",@"undo:",@"z"],@[@"Cut",@"cut:",@"x"],@[@"Copy",@"copy:",@"c"],@[@"Paste",@"paste:",@"v"],@[@"Select All",@"selectAll:",@"a"]],
        @[@"Library",@[@"Search",@"find:",@"l"],@[@"Toggle Bookmark",@"bookmark:",@"d"],@[@"Previous Bookmark",@"step:",@"[",@(-1)],@[@"Next Bookmark",@"step:",@"]",@1],@[@"Open in Browser",@"browser:",@"b"]],
        @[@"Playback",@[@"Play or Pause",@"control:",@"k",@0],@[@"Back 5 Seconds",@"control:",@"←",@1],@[@"Forward 5 Seconds",@"control:",@"→",@2],@[@"Mute",@"control:",@"m",@3]],
        @[@"Window",@[@"Close",@"performClose:",@"w"],@[@"Full Screen",@"toggleFullScreen:",@""]]
    ]) {
        NSMenu *menu=[[NSMenu alloc] initWithTitle:group[0]];
        [NSApp.mainMenu addItemWithTitle:group[0] action:nil keyEquivalent:@""].submenu=menu;
        for(NSUInteger i=1;i<group.count;i++) {
            NSArray *row=group[i];
            NSString *key=row[2];
            if([key isEqual:@"←"]) key=@"\uF702";
            if([key isEqual:@"→"]) key=@"\uF703";
            NSMenuItem *item=[menu addItemWithTitle:row[0] action:NSSelectorFromString(row[1]) keyEquivalent:key];
            if([self respondsToSelector:item.action]) item.target=self;
            if(row.count>3) item.tag=[row[3] integerValue];
        }
    }
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    [self menus];
    BOOL music=[host hasPrefix:@"music."];
    accent=music ? NSColor.systemMintColor : NSColor.systemPinkColor;
    window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1200,760) styleMask:15 backing:NSBackingStoreBuffered defer:NO];
    window.title=name;
    window.minSize=NSMakeSize(900,560);
    window.releasedWhenClosed=NO;
    window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    window.backgroundColor=[NSColor colorWithWhite:0.085 alpha:1];
    NSView *root=window.contentView;
    NSStackView *side=[NSStackView new];
    side.orientation=NSUserInterfaceLayoutOrientationVertical;
    side.alignment=NSLayoutAttributeLeading;
    side.spacing=6;
    NSButton *brand=[self button:name icon:music?@"waveform":@"play.rectangle.fill" action:@selector(navigate:)];
    brand.font=[NSFont boldSystemFontOfSize:20]; brand.contentTintColor=accent;
    [side addArrangedSubview:brand];
    [side setCustomSpacing:22 afterView:brand];
    for(NSArray *r in routes) {
        NSButton *b=[self button:r[0] icon:r[1] action:@selector(navigate:)];
        b.tag=[routes indexOfObject:r];
        [side addArrangedSubview:b];
    }
    [side setCustomSpacing:24 afterView:side.arrangedSubviews.lastObject];
    NSTextField *heading=[NSTextField labelWithString:@"SAVED ON THIS MAC"];
    heading.font=[NSFont boldSystemFontOfSize:11]; heading.textColor=accent;
    [side addArrangedSubview:heading];
    NSScrollView *scroll=[NSScrollView new]; scroll.drawsBackground=NO; scroll.hasVerticalScroller=YES;
    library=[NSStackView new]; library.orientation=NSUserInterfaceLayoutOrientationVertical;
    library.alignment=NSLayoutAttributeLeading;
    scroll.documentView=library;
    saved=[[NSUserDefaults.standardUserDefaults arrayForKey:@"Bookmarks"] mutableCopy] ?: [NSMutableArray array];
    [self refresh];
    WKWebViewConfiguration *config=[WKWebViewConfiguration new];
    config.applicationNameForUserAgent=@"Version/27.0 Safari/605.1.15";
    config.mediaTypesRequiringUserActionForPlayback=WKAudiovisualMediaTypeNone;
    web=[[WKWebView alloc] initWithFrame:NSZeroRect configuration:config];
    web.navigationDelegate=self; web.UIDelegate=self; web.allowsBackForwardNavigationGestures=YES;
    search=[NSSearchField new]; search.placeholderString=music?@"Search YouTube Music or paste a link":@"Search YouTube or paste a link";
    search.sendsWholeSearchString=YES; search.target=self; search.action=@selector(submit:);
    search.controlSize=NSControlSizeLarge;
    NSStackView *bar=[NSStackView new];
    for(NSString *sel in @[@"goBack:",@"goForward:",@"reload:"]) {
        NSButton *b=[self button:@"" icon:@[@"chevron.left",@"chevron.right",@"arrow.clockwise"][bar.arrangedSubviews.count] action:NSSelectorFromString(sel)];
        b.target=web; b.toolTip=[sel substringToIndex:sel.length-1]; [bar addArrangedSubview:b];
    }
    [bar addArrangedSubview:search];
    NSButton *save=[self button:@"" icon:@"bookmark.fill" action:@selector(bookmark:)];
    save.toolTip=@"Save or remove page (⌘D)"; save.contentTintColor=accent;
    [bar addArrangedSubview:save];
    NSStackView *dock=[NSStackView new];
    [bar.heightAnchor constraintEqualToConstant:34].active=YES;
    [dock.heightAnchor constraintEqualToConstant:34].active=YES;
    for(NSNumber *num in @[@1,@0,@2,@3]) {
        NSInteger i=num.integerValue;
        NSButton *b=[self button:@"" icon:@[@"playpause.fill",@"gobackward.5",@"goforward.5",@"speaker.slash"][i] action:@selector(control:)];
        b.tag=i; b.toolTip=@[@"Play or pause",@"Back 5 seconds",@"Forward 5 seconds",@"Toggle mute"][i];
        if(!i) b.contentTintColor=accent;
        [dock addArrangedSubview:b];
    }
    status=[NSTextField labelWithString:@"Loading…"]; status.lineBreakMode=NSLineBreakByTruncatingTail;
    [status setContentCompressionResistancePriority:200 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [status setContentHuggingPriority:100 forOrientation:NSLayoutConstraintOrientationHorizontal];
    [dock addArrangedSubview:status];
    NSButton *external=[self button:@"" icon:@"arrow.up.right.square" action:@selector(browser:)];
    external.toolTip=@"Open in browser"; [dock addArrangedSubview:external];
    for(NSView *v in @[side,scroll,web,bar,dock]) { v.translatesAutoresizingMaskIntoConstraints=NO; [root addSubview:v]; }
    library.translatesAutoresizingMaskIntoConstraints=NO;
    [NSLayoutConstraint activateConstraints:@[
        [side.leftAnchor constraintEqualToAnchor:root.leftAnchor constant:18],[side.topAnchor constraintEqualToAnchor:root.topAnchor constant:14],
        [scroll.topAnchor constraintEqualToAnchor:side.bottomAnchor constant:10],[scroll.leftAnchor constraintEqualToAnchor:side.leftAnchor],
        [scroll.widthAnchor constraintEqualToConstant:192],[scroll.bottomAnchor constraintEqualToAnchor:dock.topAnchor],
        [library.leftAnchor constraintEqualToAnchor:scroll.contentView.leftAnchor],[library.bottomAnchor constraintGreaterThanOrEqualToAnchor:scroll.contentView.bottomAnchor],
        [library.widthAnchor constraintEqualToConstant:182],
        [web.leftAnchor constraintEqualToAnchor:root.leftAnchor constant:218],[web.rightAnchor constraintEqualToAnchor:root.rightAnchor],
        [bar.leftAnchor constraintEqualToAnchor:web.leftAnchor],[bar.topAnchor constraintEqualToAnchor:root.topAnchor constant:12],
        [bar.rightAnchor constraintEqualToAnchor:root.rightAnchor constant:-14],[web.topAnchor constraintEqualToAnchor:bar.bottomAnchor constant:12],
        [dock.leftAnchor constraintEqualToAnchor:side.leftAnchor],[dock.rightAnchor constraintEqualToAnchor:bar.rightAnchor],
        [dock.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-10],[web.bottomAnchor constraintEqualToAnchor:dock.topAnchor constant:-10]
    ]];
    [NSTimer scheduledTimerWithTimeInterval:1 repeats:YES block:^(NSTimer *timer){
        if(self->web.title.length) self->status.stringValue=self->web.title;
    }];
    [window center]; [window makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES];
    [self load:@"/"];
}
@end

void launch(const char *name,const char *host,const char *prefix) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) Player *player=[[Player alloc] initWithName:@(name) host:@(host) prefix:@(prefix)];
        NSApp.delegate=player;
        [NSApp run];
    }
}
