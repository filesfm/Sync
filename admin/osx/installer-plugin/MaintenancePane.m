/*
 * SPDX-FileCopyrightText: 2026 Files.fm
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

// "Repair or remove" step of the macOS installer, the counterpart of the Windows MSI
// maintenance screen. The step only loads when the app is already installed.
// Repair continues with the normal installation; Remove and Full Remove both run
// uninstall.sh as root after a single administrator prompt. Full Remove additionally
// deletes the app's settings, logs and cache (synced files are kept either way).

#import <Cocoa/Cocoa.h>
#import <InstallerPlugins/InstallerPlugins.h>
#include <unistd.h>

static NSString *infoValue(NSBundle *bundle, NSString *key)
{
    return [bundle objectForInfoDictionaryKey:key] ?: @"";
}

@interface MaintenancePane : InstallerPane
@end

@implementation MaintenancePane {
    NSString *_appName;
    NSTextField *_subtitle;
    NSButton *_repairButton;
    NSTextField *_repairText;
    NSButton *_removeButton;
    NSTextField *_removeText;
    NSButton *_fullRemoveButton;
    NSTextField *_fullRemoveText;
    NSProgressIndicator *_spinner;
    NSTextField *_status;
    NSButton *_closeButton;
    BOOL _removing;
    BOOL _fullRemove;
}

static NSTextField *wrappingLabel(NSString *text, NSRect frame)
{
    NSTextField *label = [NSTextField wrappingLabelWithString:text];
    label.frame = frame;
    label.selectable = NO;
    return label;
}

// Gives the label the height its text needs at the given width, with its top edge at `top`.
// Returns the label's bottom edge, so the next control can go below it.
static CGFloat placeLabel(NSTextField *label, CGFloat x, CGFloat top, CGFloat width)
{
    label.preferredMaxLayoutWidth = width;
    const CGFloat height = ceil([label.cell cellSizeForBounds:NSMakeRect(0, 0, width, CGFLOAT_MAX)].height);
    label.frame = NSMakeRect(x, top - height, width, height);
    return top - height;
}

// Places a button with its top edge at `top` and returns its bottom edge.
static CGFloat placeButton(NSButton *button, CGFloat top)
{
    button.frame = NSMakeRect(16, top - 24, 130, 24);
    return top - 24;
}

- (instancetype)initWithSection:(id)parent
{
    if (!(self = [super initWithSection:parent])) {
        return nil;
    }

    NSBundle *bundle = [NSBundle bundleForClass:self.class];
    _appName = infoValue(bundle, @"FFAppName");

    // Installer gives a plugin pane 418 x 330 points.
    NSView *view = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 418, 330)];

    _subtitle = wrappingLabel([NSString stringWithFormat:@"%@ is already installed on this Mac. Select the operation you wish to perform.", _appName],
                              NSZeroRect);
    [view addSubview:_subtitle];

    _repairButton = [NSButton buttonWithTitle:@"Repair" target:self action:@selector(repair:)];
    [view addSubview:_repairButton];
    _repairText = wrappingLabel([NSString stringWithFormat:@"Reinstalls %@ to fix missing or damaged files. Your accounts, settings and synced files are kept.", _appName],
                                NSZeroRect);
    [view addSubview:_repairText];

    _removeButton = [NSButton buttonWithTitle:@"Remove" target:self action:@selector(remove:)];
    [view addSubview:_removeButton];
    _removeText = wrappingLabel([NSString stringWithFormat:@"Removes %@ from this Mac. Your settings and synced files are kept.", _appName],
                                NSZeroRect);
    [view addSubview:_removeText];

    _fullRemoveButton = [NSButton buttonWithTitle:@"Full Remove" target:self action:@selector(fullRemove:)];
    [view addSubview:_fullRemoveButton];
    _fullRemoveText = wrappingLabel([NSString stringWithFormat:@"Removes %@ from this Mac, and also deletes its settings, logs and cache. Your synced files are kept.", _appName],
                                NSZeroRect);
    [view addSubview:_fullRemoveText];

    // Lay out top to bottom, each description as tall as its text, so no line is cut off.
    CGFloat y = placeLabel(_subtitle, 20, 326, 378) - 12;
    y = placeLabel(_repairText, 40, placeButton(_repairButton, y) - 4, 358) - 14;
    y = placeLabel(_removeText, 40, placeButton(_removeButton, y) - 4, 358) - 14;
    y = placeLabel(_fullRemoveText, 40, placeButton(_fullRemoveButton, y) - 4, 358) - 10;

    _spinner = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(20, y - 16, 16, 16)];
    _spinner.style = NSProgressIndicatorStyleSpinning;
    _spinner.controlSize = NSControlSizeSmall;
    _spinner.displayedWhenStopped = NO;
    [view addSubview:_spinner];

    _status = wrappingLabel(@"", NSMakeRect(44, 4, 354, MAX(y - 4, 32)));
    [view addSubview:_status];

    _closeButton = [NSButton buttonWithTitle:@"Close" target:self action:@selector(closeInstaller:)];
    _closeButton.frame = NSMakeRect(16, 256, 160, 24);
    _closeButton.hidden = YES;
    [view addSubview:_closeButton];

    self.contentView = view;
    return self;
}

- (NSString *)title
{
    return @"Install, repair or remove";
}

- (void)willEnterPane:(InstallerSectionDirection)dir
{
    // Like the MSI: nothing goes ahead until Repair or Remove is chosen.
    self.nextEnabled = NO;
}
- (void)repair:(id)sender
{
    self.nextEnabled = YES;
    [self gotoNextPane];
}

- (void)remove:(id)sender
{
    NSAlert *alert = [[NSAlert alloc] init];
    alert.messageText = [NSString stringWithFormat:@"Remove %@?", _appName];
    alert.informativeText = @"The app, its Finder sidebar entries, its login item and its Finder extension will be removed. "
                            @"Your settings, logins and synced files are kept. You will be asked for an administrator password.";
    [alert addButtonWithTitle:@"Remove"];
    [alert addButtonWithTitle:@"Cancel"];
    alert.buttons.firstObject.hasDestructiveAction = YES;

    [alert beginSheetModalForWindow:self.contentView.window completionHandler:^(NSModalResponse response) {
        if (response == NSAlertFirstButtonReturn) {
            _fullRemove = NO;
            [self runUninstall];
        }
    }];
}

- (void)fullRemove:(id)sender
{
    NSAlert *alert = [[NSAlert alloc] init];
    alert.messageText = [NSString stringWithFormat:@"Full Remove %@?", _appName];
    alert.informativeText = @"The app, its Dock icon, its Finder sidebar entries, its login item and its Finder extension will be removed, "
                            @"and its settings, logs and cache will be deleted. Your synced files and logins are kept. "
                            @"You will be asked for an administrator password.";
    [alert addButtonWithTitle:@"Full Remove"];
    [alert addButtonWithTitle:@"Cancel"];
    alert.buttons.firstObject.hasDestructiveAction = YES;

    [alert beginSheetModalForWindow:self.contentView.window completionHandler:^(NSModalResponse response) {
        if (response == NSAlertFirstButtonReturn) {
            _fullRemove = YES;
            [self runUninstall];
        }
    }];
}

- (void)setBusy:(BOOL)busy
{
    _removing = busy;
    _repairButton.enabled = !busy;
    _removeButton.enabled = !busy;
    _fullRemoveButton.enabled = !busy;
    self.previousEnabled = !busy;
    if (busy) {
        [_spinner startAnimation:nil];
    } else {
        [_spinner stopAnimation:nil];
    }
}

- (void)runUninstall
{
    [self setBusy:YES];
    _status.stringValue = [NSString stringWithFormat:@"Removing %@…", _appName];

    NSString *script = [[NSBundle bundleForClass:self.class] pathForResource:@"uninstall" ofType:@"sh"];
    NSString *logPath = [NSHomeDirectory() stringByAppendingPathComponent:
                                               [NSString stringWithFormat:@"Library/Logs/%@ uninstall.log", _appName]];
    NSString *uid = [NSString stringWithFormat:@"%u", getuid()];
    NSString *user = NSUserName();
    NSString *full = _fullRemove ? @"full" : @"";

    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        // One administrator prompt; the script itself runs the per-user steps as this user.
        NSString *const doShellScript = @"do shell script \"/bin/bash \" & quoted form of item 1 of argv & \" \" & quoted form of item 2 of argv & \" \" "
                                        @"& quoted form of item 3 of argv & \" \" & quoted form of item 5 of argv & \" >> \" & quoted form of item 4 of argv & \" 2>&1\" with administrator privileges";
        NSTask *task = [[NSTask alloc] init];
        task.executableURL = [NSURL fileURLWithPath:@"/usr/bin/osascript"];
        task.arguments = @[
            @"-e", @"on run argv",
            @"-e", doShellScript,
            @"-e", @"end run",
            script ?: @"", uid, user, logPath, full,
        ];
        NSPipe *errors = [NSPipe pipe];
        task.standardError = errors;
        task.standardOutput = [NSFileHandle fileHandleWithNullDevice];

        NSError *error = nil;
        int status = -1;
        NSString *errorText = @"";
        if (script && [task launchAndReturnError:&error]) {
            NSData *errorData = [errors.fileHandleForReading readDataToEndOfFile];
            [task waitUntilExit];
            status = task.terminationStatus;
            errorText = [[NSString alloc] initWithData:errorData encoding:NSUTF8StringEncoding] ?: @"";
        } else {
            errorText = error.localizedDescription ?: @"The uninstall script is missing from the installer.";
        }

        dispatch_async(dispatch_get_main_queue(), ^{
            [self uninstallFinished:status errorText:errorText logPath:logPath];
        });
    });
}

- (void)uninstallFinished:(int)status errorText:(NSString *)errorText logPath:(NSString *)logPath
{
    [self setBusy:NO];

    if (status == 0) {
        _subtitle.hidden = YES;
        _repairButton.hidden = YES;
        _repairText.hidden = YES;
        _removeButton.hidden = YES;
        _removeText.hidden = YES;
        _fullRemoveButton.hidden = YES;
        _fullRemoveText.hidden = YES;
        _status.stringValue = _fullRemove
            ? [NSString stringWithFormat:@"%@ was removed from this Mac, along with its settings, logs and cache.\n\nYour synced files were kept.", _appName]
            : [NSString stringWithFormat:@"%@ was removed from this Mac.\n\nYour settings and synced files were kept.", _appName];
        // The message, as tall as its text, then the Close button below it.
        const CGFloat messageBottom = placeLabel(_status, 20, 326, 378);
        _closeButton.frame = NSMakeRect(16, messageBottom - 16 - 24, 160, 24);
        _closeButton.hidden = NO;
        self.previousEnabled = NO;
        self.nextEnabled = NO;
        return;
    }

    // -128 is "User canceled" from the administrator prompt.
    if ([errorText containsString:@"(-128)"]) {
        _status.stringValue = @"Removal was cancelled. Nothing was changed.";
        return;
    }

    _status.stringValue = [NSString stringWithFormat:@"%@ could not be removed. Details are in “%@”.",
                                                     _appName, [logPath stringByAbbreviatingWithTildeInPath]];
}

- (BOOL)shouldExitPane:(InstallerSectionDirection)dir
{
    return !_removing;
}

- (void)closeInstaller:(id)sender
{
    // On current macOS the pane runs in a helper process of Installer, so [NSApp terminate:] would end only
    // that helper, and Installer would report that "a program run by this package" failed. Ask Installer
    // itself to quit: the frontmost Installer is the one showing this pane.
    NSRunningApplication *installer = nil;
    NSRunningApplication *frontmost = NSWorkspace.sharedWorkspace.frontmostApplication;
    if ([frontmost.bundleIdentifier isEqualToString:@"com.apple.installer"]) {
        installer = frontmost;
    } else {
        installer = [NSRunningApplication runningApplicationsWithBundleIdentifier:@"com.apple.installer"].firstObject;
    }

    if (installer && installer.processIdentifier != getpid() && [installer terminate]) {
        return;
    }
    if (installer.processIdentifier == getpid()) {
        // Older macOS: the pane runs inside Installer itself.
        [NSApp terminate:nil];
        return;
    }

    _closeButton.hidden = YES;
    _status.stringValue = [_status.stringValue stringByAppendingString:@"\n\nYou can now close this window."];
    placeLabel(_status, 20, 326, 378);
}

@end

@interface MaintenanceSection : InstallerSection
@end

@implementation MaintenanceSection {
    InstallerPane *_pane;
}

// Only offer Repair / Remove when the app is already installed, like the MSI maintenance mode.
- (BOOL)shouldLoad
{
    NSString *appPath = infoValue([NSBundle bundleForClass:self.class], @"FFAppPath");
    return appPath.length > 0 && [[NSFileManager defaultManager] fileExistsAtPath:appPath];
}

- (InstallerPane *)firstPane
{
    if (!_pane) {
        _pane = [[MaintenancePane alloc] initWithSection:self];
    }
    return _pane;
}

@end
