#import <Sparkle/Sparkle.h>

@interface MainframeUpdates : NSObject <NSMenuItemValidation, SPUStandardUserDriverDelegate>
-(instancetype)initWithMenu:(NSMenu *)menu;
-(instancetype)initWithMenu:(NSMenu *)menu controllerClass:(Class)controllerClass;
-(void)playbackStopped;
@end

@implementation MainframeUpdates {
    SPUStandardUpdaterController *controller;
    NSMenuItem *check;
    BOOL pending;
}

-(instancetype)initWithMenu:(NSMenu *)menu{
    Class updater=Nil;
    if(@available(macOS 12.0,*)){
        NSURL *url=[NSBundle.mainBundle.privateFrameworksURL URLByAppendingPathComponent:@"Sparkle.framework"];
        updater=[[NSBundle bundleWithURL:url] classNamed:@"SPUStandardUpdaterController"];
    }
    return [self initWithMenu:menu controllerClass:updater];
}

-(instancetype)initWithMenu:(NSMenu *)menu controllerClass:(Class)controllerClass{
    if(!(self=[super init]))return nil;
    controller=[[controllerClass alloc] initWithStartingUpdater:NO updaterDelegate:nil userDriverDelegate:self];
    [menu insertItem:NSMenuItem.separatorItem atIndex:0];
    if(!controller){
        [menu insertItemWithTitle:@"View Releases…" action:@selector(viewReleases:) keyEquivalent:@"" atIndex:0].target=self;
        return self;
    }
    check=[menu insertItemWithTitle:@"Check for Updates…" action:@selector(checkForUpdates:) keyEquivalent:@"" atIndex:0];
    check.target=controller;
    [menu insertItemWithTitle:@"Check Automatically" action:@selector(toggleChecks:) keyEquivalent:@"" atIndex:1].target=self;
    [menu insertItemWithTitle:@"Install Updates on Quit" action:@selector(toggleInstallation:) keyEquivalent:@"" atIndex:2].target=self;
    [controller startUpdater];
    return self;
}

-(void)viewReleases:(id)sender{
    NSString *url=[NSBundle.mainBundle objectForInfoDictionaryKey:@"MSReleasesURL"];
    [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:url]];
}

-(void)toggleChecks:(id)sender{
    controller.updater.automaticallyChecksForUpdates=!controller.updater.automaticallyChecksForUpdates;
}

-(void)toggleInstallation:(id)sender{
    controller.updater.automaticallyDownloadsUpdates=!controller.updater.automaticallyDownloadsUpdates;
}

-(BOOL)validateMenuItem:(NSMenuItem *)item{
    if(item.action==@selector(toggleChecks:))item.state=controller.updater.automaticallyChecksForUpdates;
    if(item.action==@selector(toggleInstallation:)){
        BOOL enabled=controller.updater.automaticallyChecksForUpdates;
        item.state=enabled && controller.updater.automaticallyDownloadsUpdates;
        return enabled;
    }
    return YES;
}

-(BOOL)supportsGentleScheduledUpdateReminders{return YES;}

-(BOOL)standardUserDriverShouldHandleShowingScheduledUpdate:(SUAppcastItem *)item andInImmediateFocus:(BOOL)focus{
    return !audio.playing;
}

-(void)standardUserDriverWillHandleShowingUpdate:(BOOL)show forUpdate:(SUAppcastItem *)item state:(SPUUserUpdateState *)state{
    pending=!show;
    check.title=pending?@"Update Available…":@"Check for Updates…";
}

-(void)standardUserDriverDidReceiveUserAttentionForUpdate:(SUAppcastItem *)item{
    [self clearReminder];
}

-(void)standardUserDriverWillFinishUpdateSession{
    [self clearReminder];
}

-(void)clearReminder{
    pending=NO;
    check.title=@"Check for Updates…";
}

-(void)playbackStopped{
    if(!pending)return;
    dispatch_async(dispatch_get_main_queue(),^{
        if(!audio.playing && self->pending && self->controller.updater.canCheckForUpdates){
            self->pending=NO;
            [self->controller checkForUpdates:nil];
        }
    });
}
@end
