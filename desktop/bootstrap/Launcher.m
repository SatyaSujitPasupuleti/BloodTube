#import <Cocoa/Cocoa.h>
#include <unistd.h>

static NSColor *rgb(unsigned value) {
    return [NSColor colorWithSRGBRed:(value>>16)/255.0 green:((value>>8)&255)/255.0
                                blue:(value&255)/255.0 alpha:1];
}

@interface SetupHeader : NSView
@end
@implementation SetupHeader
- (void)drawRect:(NSRect)dirty {
    [[[NSGradient alloc] initWithStartingColor:rgb(0xb8cce1) endingColor:rgb(0x506d91)]
        drawInRect:self.bounds angle:-90];
    [rgb(0x354d69) setFill];
    NSRectFill(NSMakeRect(0,0,self.bounds.size.width,1));
    NSFont *font = [NSFont boldSystemFontOfSize:18];
    NSDictionary *white = @{NSFontAttributeName:font, NSForegroundColorAttributeName:NSColor.whiteColor};
    [@"Blood" drawAtPoint:NSMakePoint(18,16) withAttributes:
        @{NSFontAttributeName:font, NSForegroundColorAttributeName:rgb(0x142337)}];
    CGFloat x = 20 + [@"Blood" sizeWithAttributes:white].width;
    NSBezierPath *badge = [NSBezierPath bezierPathWithRoundedRect:
        NSMakeRect(x,12,12+[@"Tube" sizeWithAttributes:white].width,30) xRadius:7 yRadius:7];
    [[[NSGradient alloc] initWithStartingColor:rgb(0xff5540) endingColor:rgb(0xa50804)]
        drawInBezierPath:badge angle:-90];
    [rgb(0x9a1915) setStroke];
    [badge stroke];
    [@"Tube" drawAtPoint:NSMakePoint(x+6,16) withAttributes:white];
    [@"Setup" drawAtPoint:NSMakePoint(385,17) withAttributes:
        @{NSFontAttributeName:[NSFont boldSystemFontOfSize:15], NSForegroundColorAttributeName:NSColor.whiteColor}];
}
@end

@interface Setup : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property(nonatomic) NSWindow *window;
@property(nonatomic) NSTextField *title, *detail, *step;
@property(nonatomic) NSButton *retry, *quit;
@property(nonatomic) NSProgressIndicator *bar;
@property(atomic) NSTask *task;
@property(atomic) BOOL cancelled;
@property(nonatomic) char **arguments;
@end

@implementation Setup
- (NSTextField *)label:(NSRect)frame size:(CGFloat)size bold:(BOOL)bold {
    NSTextField *label = [NSTextField wrappingLabelWithString:@""];
    label.frame = frame;
    label.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    label.textColor = rgb(bold ? 0x1e344e : 0x465e78);
    [self.window.contentView addSubview:label];
    return label;
}
- (void)show {
    if (self.window) return;
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,456,244)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable
        backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
    self.window.title = @"BloodTube Setup";
    self.window.delegate = self;
    self.window.backgroundColor = rgb(0xf1f4f8);
    [self.window.contentView addSubview:[[SetupHeader alloc] initWithFrame:NSMakeRect(0,190,456,54)]];
    self.title = [self label:NSMakeRect(22,141,346,28) size:17 bold:YES];
    self.step = [self label:NSMakeRect(370,143,64,21) size:13 bold:NO];
    self.step.alignment = NSTextAlignmentRight;
    self.bar = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(22,116,412,18)];
    self.bar.maxValue = 100;
    [self.window.contentView addSubview:self.bar];
    self.detail = [self label:NSMakeRect(22,60,412,48) size:13 bold:NO];
    self.quit = [NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancel:)];
    self.quit.frame = NSMakeRect(345,15,94,32);
    self.quit.keyEquivalent = @"\033";
    self.retry = [NSButton buttonWithTitle:@"Retry" target:self action:@selector(start:)];
    self.retry.frame = self.quit.frame;
    self.retry.keyEquivalent = @"\r";
    self.retry.hidden = YES;
    [self.window.contentView addSubview:self.quit];
    [self.window.contentView addSubview:self.retry];
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
}
- (void)cancel:(id)sender {
    self.cancelled = YES;
    self.quit.enabled = NO;
    self.title.stringValue = @"Closing setup…";
    if (!self.task) exit(0);
    if (self.task.running) [self.task terminate];
}
- (BOOL)windowShouldClose:(NSWindow *)sender { [self cancel:nil]; return NO; }
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app {
    [self cancel:nil];
    return NSTerminateLater;
}
- (void)update:(NSString *)phase component:(NSString *)name index:(int)index bytes:(double)n total:(double)total {
    if (self.cancelled) return;
    [self show];
    self.step.stringValue = [NSString stringWithFormat:@"%d of 2",index];
    self.bar.indeterminate = total <= 0;
    if (total > 0) {
        self.bar.doubleValue = MIN(100,100*n/total);
        self.title.stringValue = [@"Downloading " stringByAppendingString:name];
        self.detail.stringValue = [NSString stringWithFormat:@"%.1f of %.1f MB  •  %.0f%%", n/1e6,total/1e6,self.bar.doubleValue];
    } else {
        [self.bar startAnimation:nil];
        self.title.stringValue = [phase stringByAppendingString:name];
        self.detail.stringValue = @"BloodTube will open automatically when setup finishes.";
    }
}
- (void)failed:(NSString *)reason {
    if (self.cancelled) exit(0);
    [self show];
    self.title.stringValue = @"Setup couldn’t finish";
    self.detail.stringValue = reason;
    [self.bar stopAnimation:nil];
    self.bar.indeterminate = NO;
    self.bar.doubleValue = 0;
    self.quit.title = @"Quit";
    self.quit.frame = NSMakeRect(249,15,94,32);
    self.retry.hidden = NO;
}
- (NSString *)install:(NSString *)script name:(NSString *)name index:(int)index {
    NSTask *task = [NSTask new];
    task.executableURL = [NSURL fileURLWithPath:@"/bin/sh"];
    NSString *base = NSBundle.mainBundle.resourcePath;
    task.arguments = @[[base stringByAppendingPathComponent:script],base];
    NSMutableDictionary *env = NSProcessInfo.processInfo.environment.mutableCopy;
    env[@"BT_SETUP_PROGRESS"] = @"1";
    task.environment = env;
    NSPipe *pipe = [NSPipe pipe];
    task.standardOutput = pipe;
    self.task = task;
    if (self.cancelled) exit(0);
    if (![task launchAndReturnError:NULL]) {
        self.task = nil;
        return @"Couldn’t start the installer. Check that the app is intact and retry.";
    }
    NSString *reason = @"Check available space and permissions in your Library folder, then retry.";
    FILE *stream = fdopen(dup(pipe.fileHandleForReading.fileDescriptor),"r");
    char line[512];
    while (stream && fgets(line,sizeof(line),stream)) {
        if (self.cancelled) { if (task.running) [task terminate]; break; }
        double n = 0, total = 0;
        NSString *phase;
        if (sscanf(line,"BT download %lf %lf",&n,&total)==2) phase = @"Downloading ";
        else if (!strcmp(line,"BT verify\n")) phase = @"Verifying ";
        else if (!strcmp(line,"BT install\n")) phase = @"Installing ";
        else if (!strcmp(line,"BT network\n")) { reason = @"Can’t download from GitHub. Check your internet connection and retry."; continue; }
        else if (!strcmp(line,"BT damaged\n")) { reason = @"The download failed verification. Retry to get a fresh copy."; continue; }
        else continue;
        dispatch_async(dispatch_get_main_queue(), ^{ [self update:phase component:name index:index bytes:n total:total]; });
    }
    if (stream) fclose(stream);
    [task waitUntilExit];
    self.task = nil;
    if (self.cancelled) exit(0);
    return task.terminationStatus ? reason : nil;
}
- (void)start:(id)sender {
    self.retry.hidden = YES;
    self.quit.frame = NSMakeRect(345,15,94,32);
    self.quit.title = @"Cancel";
    if (self.window) [self update:@"Checking " component:@"downloads" index:1 bytes:0 total:0];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0), ^{
        NSString *error = [self install:@"mac.sh" name:@"video player" index:1];
        if (!error) error = [self install:@"helper.sh" name:@"video helper" index:2];
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.cancelled) exit(0);
            if (error) { [self failed:error]; return; }
            NSString *libs = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/BloodTube/iina-1.5.2"];
            setenv("DYLD_LIBRARY_PATH",libs.fileSystemRepresentation,1);
            NSString *client = [NSBundle.mainBundle.executablePath stringByAppendingString:@"Client"];
            self.arguments[0] = (char *)client.fileSystemRepresentation;
            execv(self.arguments[0],self.arguments);
            [self failed:@"Couldn’t open the BloodTube client. Check the app and retry."];
        });
    });
}
- (void)applicationDidFinishLaunching:(NSNotification *)note { [self start:nil]; }
@end

int main(int argc,char **argv) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        __attribute__((objc_precise_lifetime)) Setup *setup = [Setup new];
        setup.arguments = argv;
        NSApp.delegate = setup;
        [NSApp run];
        (void)setup;
    }
    return 0;
}
