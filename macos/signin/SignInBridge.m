#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>

static BOOL isAutodeskCallback(NSString *url)
{
    NSRange separator = [url rangeOfString:@":"];
    if (separator.location == NSNotFound || separator.location + 1 >= url.length)
        return NO;
    if ([url rangeOfCharacterFromSet:NSCharacterSet.controlCharacterSet].location != NSNotFound)
        return NO;

    NSString *scheme = [[url substringToIndex:separator.location] lowercaseString];
    return [scheme isEqualToString:@"adskidmgr"] || [scheme isEqualToString:@"adsk.idmgr"];
}

static NSString *identityManager(NSString *prefix)
{
    NSString *directory = [prefix stringByAppendingPathComponent:
        @"drive_c/Program Files/Autodesk/AdskIdentityManager"];
    NSFileManager *files = NSFileManager.defaultManager;
    NSArray<NSString *> *versions = [files contentsOfDirectoryAtPath:directory error:nil];
    NSRegularExpression *versionPattern =
        [NSRegularExpression regularExpressionWithPattern:@"^[0-9]+(?:\\.[0-9]+)*$" options:0 error:nil];

    versions = [versions sortedArrayUsingComparator:^NSComparisonResult(NSString *left, NSString *right) {
        return [right compare:left options:NSNumericSearch | NSLiteralSearch];
    }];

    for (NSString *version in versions) {
        NSRange range = NSMakeRange(0, version.length);
        if ([versionPattern numberOfMatchesInString:version options:0 range:range] == 0)
            continue;

        NSString *program = [[directory stringByAppendingPathComponent:version]
            stringByAppendingPathComponent:@"AdskIdentityManager.exe"];
        BOOL isDirectory = NO;
        if ([files fileExistsAtPath:program isDirectory:&isDirectory] && !isDirectory)
            return program;
    }
    return nil;
}

static BOOL forwardCallback(NSString *url)
{
    NSBundle *bundle = NSBundle.mainBundle;
    NSString *runtime = [bundle objectForInfoDictionaryKey:@"RevitMacWineRuntime"];
    NSDictionary<NSString *, NSString *> *prefixes = @{
        @"staging": @"staging-11.23-2027",
        @"staging-ported": @"staging-11.23-ported-2027",
        @"staging-p7x": @"staging-11.23-p7x-2027",
        @"revitmac-native": @"wine-11.23-revitmac-2027",
        @"highball": @"highball-crossover-2027",
        @"highball-dxmt": @"highball-crossover-2027"
    };
    if (runtime == nil || prefixes[runtime] == nil)
        return NO;

    NSString *prefixName = prefixes[runtime];
    if ([runtime isEqualToString:@"revitmac-native"]) {
        id configuredPrefix = [bundle objectForInfoDictionaryKey:@"RevitMacWinePrefix"];
        if (configuredPrefix != nil) {
            if (![configuredPrefix isKindOfClass:NSString.class])
                return NO;
            NSString *name = configuredPrefix;
            NSCharacterSet *allowed = [NSCharacterSet characterSetWithCharactersInString:
                @"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-"];
            if (name.length == 0 || [name isEqualToString:@"."] || [name isEqualToString:@".."]
                || [name rangeOfCharacterFromSet:allowed.invertedSet].location != NSNotFound)
                return NO;
            prefixName = name;
        }
    }

    NSURL *project = bundle.bundleURL.URLByDeletingLastPathComponent.URLByDeletingLastPathComponent;
    NSString *prefixesDirectory = [project.path stringByAppendingPathComponent:@"local/prefixes"];
    NSString *program = identityManager([prefixesDirectory stringByAppendingPathComponent:prefixName]);
    NSURL *runner = [project URLByAppendingPathComponent:@"scripts/wine-run.sh"];
    if (program == nil || ![NSFileManager.defaultManager isExecutableFileAtPath:runner.path])
        return NO;

    NSTask *process = [[NSTask alloc] init];
    process.executableURL = runner;
    process.arguments = @[runtime, program, url];
    process.currentDirectoryURL = project;
    process.standardInput = NSFileHandle.fileHandleWithNullDevice;
    process.standardOutput = NSFileHandle.fileHandleWithNullDevice;
    process.standardError = NSFileHandle.fileHandleWithNullDevice;
    NSMutableDictionary<NSString *, NSString *> *environment =
        [NSProcessInfo.processInfo.environment mutableCopy];
    environment[@"WINEDEBUG"] = @"-all";
    [environment removeObjectForKey:@"REVITMAC_STAGING_WINE"];
    [environment removeObjectForKey:@"REVITMAC_NATIVE_PREFIX"];
    if ([runtime isEqualToString:@"revitmac-native"])
        environment[@"REVITMAC_NATIVE_PREFIX"] = prefixName;
    process.environment = environment;
    return [process launchAndReturnError:nil];
}

@interface SignInBridge : NSObject <NSApplicationDelegate>
@end

@implementation SignInBridge

- (void)handleOpenURL:(NSAppleEventDescriptor *)event reply:(NSAppleEventDescriptor *)reply
{
    (void)reply;
    NSString *url = [event paramDescriptorForKeyword:keyDirectObject].stringValue;
    if (url == nil || !isAutodeskCallback(url))
        return;

    if (!forwardCallback(url)) {
        NSAlert *alert = [[NSAlert alloc] init];
        alert.messageText = @"RevitMac could not start Autodesk Identity Manager";
        alert.informativeText = @"Check the configured Wine engine and the RevitMac prefix.";
        [alert runModal];
    }
}

- (void)applicationWillFinishLaunching:(NSNotification *)notification
{
    (void)notification;
    [NSAppleEventManager.sharedAppleEventManager setEventHandler:self
        andSelector:@selector(handleOpenURL:reply:) forEventClass:kInternetEventClass andEventID:kAEGetURL];
}

@end

int main(void)
{
    @autoreleasepool {
        NSApplication *application = NSApplication.sharedApplication;
        __attribute__((objc_precise_lifetime)) SignInBridge *bridge = [[SignInBridge alloc] init];
        application.delegate = bridge;
        [application run];
    }
    return 0;
}
