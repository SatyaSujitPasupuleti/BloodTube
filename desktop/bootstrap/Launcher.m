#import <Cocoa/Cocoa.h>
#include <unistd.h>

// Replace this process so the client retains the original PID and app bundle.
int main(int argc, char **argv) {
    @autoreleasepool {
        NSBundle *app = NSBundle.mainBundle;
        NSTask *setup = [NSTask new];
        setup.executableURL = [NSURL fileURLWithPath:@"/bin/sh"];
        setup.arguments = @[[app pathForResource:@"mac" ofType:@"sh"], app.resourcePath];
        [setup launch];
        [setup waitUntilExit];
        if (setup.terminationStatus == 0) {
            NSString *libs = [NSHomeDirectory() stringByAppendingPathComponent:
                @"Library/Application Support/BloodTube/iina-1.5.2"];
            setenv("DYLD_LIBRARY_PATH", libs.fileSystemRepresentation, 1);
            NSString *client = [app.executablePath stringByAppendingString:@"Client"];
            argv[0] = (char *)client.fileSystemRepresentation;
            execv(argv[0], argv);
        }
        [NSApplication sharedApplication];
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"BloodTube couldn't start the video player";
        alert.informativeText = @"Check your connection to GitHub and available disk space, then reopen BloodTube.";
        [alert runModal];
        return 1;
    }
}
