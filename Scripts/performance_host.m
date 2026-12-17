// Optional Mac host sampler for Scripts/performance.py. Never changes application focus.
#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>

int main(void)
{
    @autoreleasepool {
        NSProcessInfo *process = NSProcessInfo.processInfo;
        NSScreen *screen = NSScreen.mainScreen;
        NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
        pid_t front = [app.executableURL.lastPathComponent isEqualToString:@"Priston"] ? app.processIdentifier : 0;
        printf("thermal=%ld low_power=%d scale=%.2f max_hz=%ld display_points=%.0fx%.0f asleep=%d front_game=%d\n",
               (long)process.thermalState, process.lowPowerModeEnabled, screen.backingScaleFactor,
               (long)screen.maximumFramesPerSecond, screen.frame.size.width, screen.frame.size.height,
               CGDisplayIsAsleep(CGMainDisplayID()), front);

        // Only report on-screen game windows. No pixels, titles or other applications.
        NSArray *windows = CFBridgingRelease(CGWindowListCopyWindowInfo(
            kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
        for (NSDictionary *window in windows) {
            if (![window[(__bridge id)kCGWindowOwnerName] isEqualToString:@"Priston"] ||
                [window[(__bridge id)kCGWindowLayer] intValue] != 0) continue;
            CGRect bounds;
            if (CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)window[(__bridge id)kCGWindowBounds], &bounds) &&
                bounds.size.width > 400) {
                printf("visible_game=%d window_points=%.0fx%.0f\n",
                       [window[(__bridge id)kCGWindowOwnerPID] intValue], bounds.size.width, bounds.size.height);
            }
        }
    }
    return 0;
}
