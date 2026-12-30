#define MAINFRAME_UPDATES 1
#define main panelMain
#include "main.m"
#undef main

@interface TestController : NSObject
@property BOOL automaticallyChecksForUpdates, automaticallyDownloadsUpdates, canCheckForUpdates;
@property unsigned starts, checks;
@property(weak) id<SPUStandardUserDriverDelegate> driver;
@end
@implementation TestController
-(instancetype)initWithStartingUpdater:(BOOL)start updaterDelegate:(id<SPUUpdaterDelegate>)delegate
                    userDriverDelegate:(id<SPUStandardUserDriverDelegate>)driver{
    assert(!start);
    if((self=[super init])){
        _driver=driver;
        _canCheckForUpdates=YES;
    }
    return self;
}
-(TestController *)updater{return self;}
-(void)startUpdater{self.starts++;}
-(void)checkForUpdates:(id)sender{self.checks++;}
@end

@interface SilentPanel : Panel
@end
@implementation SilentPanel
-(void)sound:(int)kind{}
@end

static void selectItem(NSMenuItem *item){
    id target=item.target;
    assert([target respondsToSelector:item.action]);
    void (*invoke)(id,SEL,id)=(void (*)(id,SEL,id))[target methodForSelector:item.action];
    invoke(target,item.action,item);
}

static void drainMainQueue(void){
    __block BOOL done=NO;
    dispatch_async(dispatch_get_main_queue(),^{done=YES;});
    for(int i=0;!done && i<20;i++)CFRunLoopRunInMode(kCFRunLoopDefaultMode,.01,true);
    assert(done);
}

static void checkOptions(NSMenu *menu,MainframeUpdates *updates,TestController *controller){
    NSMenuItem *checks=[menu itemWithTitle:@"Check Automatically"];
    NSMenuItem *install=[menu itemWithTitle:@"Install Updates on Quit"];
    assert(checks.target==updates && install.target==updates);
    assert([updates validateMenuItem:checks] && !checks.state);
    assert(![updates validateMenuItem:install] && !install.state);
    selectItem(checks);
    assert(controller.automaticallyChecksForUpdates && [updates validateMenuItem:checks] && checks.state);
    assert([updates validateMenuItem:install] && !install.state);
    selectItem(install);
    assert(controller.automaticallyDownloadsUpdates && [updates validateMenuItem:install] && install.state);
    selectItem(checks);
    assert(![updates validateMenuItem:install] && !install.state);
    selectItem(checks);
    assert([updates validateMenuItem:install] && install.state);
    selectItem(install);
    assert(!controller.automaticallyDownloadsUpdates && !controller.checks);
}

static void setPlaying(Panel *panel,BOOL playing){
    [panel toggle];
    assert(audio.playing==playing);
}

static void checkPlayback(Panel *panel,MainframeUpdates *updates,NSMenuItem *check){
    TestController *controller=check.target;
    SUAppcastItem *item=(id)[NSObject new];
    SPUUserUpdateState *state=(id)[NSObject new];
    assert(updates.supportsGentleScheduledUpdateReminders);
    assert([updates standardUserDriverShouldHandleShowingScheduledUpdate:item andInImmediateFocus:YES]);
    setPlaying(panel,YES);
    selectItem(check);
    assert(controller.checks==1 && audio.playing && !audio.queue);
    [panel setCompactLayout:YES];
    assert(![updates standardUserDriverShouldHandleShowingScheduledUpdate:item andInImmediateFocus:NO]);
    assert(![updates standardUserDriverShouldHandleShowingScheduledUpdate:item andInImmediateFocus:YES]);
    [updates standardUserDriverWillHandleShowingUpdate:NO forUpdate:item state:state];
    assert([check.title isEqual:@"Update Available…"] && controller.checks==1);
    setPlaying(panel,NO);
    setPlaying(panel,YES);
    drainMainQueue();
    assert(audio.playing && compact && controller.checks==1);
    setPlaying(panel,NO);
    setPlaying(panel,YES);
    setPlaying(panel,NO);
    drainMainQueue();
    assert(!audio.playing && compact && controller.checks==2);
    [updates standardUserDriverWillFinishUpdateSession];
    assert([check.title isEqual:@"Check for Updates…"]);
    [panel setCompactLayout:NO];
    setPlaying(panel,YES);
    [updates standardUserDriverWillHandleShowingUpdate:NO forUpdate:item state:state];
    controller.canCheckForUpdates=NO;
    setPlaying(panel,NO);
    drainMainQueue();
    assert(controller.checks==2);
    controller.canCheckForUpdates=YES;
    setPlaying(panel,YES);
    setPlaying(panel,NO);
    [updates standardUserDriverWillFinishUpdateSession];
    drainMainQueue();
    assert([check.title isEqual:@"Check for Updates…"] && controller.checks==2);
    setPlaying(panel,YES);
    [updates standardUserDriverWillHandleShowingUpdate:NO forUpdate:item state:state];
    selectItem(check);
    [updates standardUserDriverDidReceiveUserAttentionForUpdate:item];
    setPlaying(panel,NO);
    drainMainQueue();
    assert([check.title isEqual:@"Check for Updates…"] && controller.checks==3);
    [updates standardUserDriverWillHandleShowingUpdate:YES forUpdate:item state:state];
    setPlaying(panel,YES);
    setPlaying(panel,NO);
    drainMainQueue();
    assert(controller.checks==3 && controller.starts==1 && !audio.playing && !audio.queue && !audio.click);
}

int main(void){
    @autoreleasepool {
        NSMenu *fallback=[NSMenu new];
        MainframeUpdates *manual=[[MainframeUpdates alloc] initWithMenu:fallback controllerClass:Nil];
        NSMenuItem *link=[fallback itemWithTitle:@"View Releases…"];
        assert(link.target==manual && link.action==@selector(viewReleases:) && fallback.numberOfItems==2);
        SilentPanel *panel=[[SilentPanel alloc] initWithFrame:panelBounds()];
        NSMenu *menu=[NSMenu new];
        NSMenuItem *sounds=[menu addItemWithTitle:@"Control Sounds" action:@selector(toggleSounds:) keyEquivalent:@""];
        @autoreleasepool {
            [panel setValue:[[MainframeUpdates alloc] initWithMenu:menu controllerClass:TestController.class] forKey:@"updates"];
        }
        MainframeUpdates *updates=[panel valueForKey:@"updates"];
        NSMenuItem *check=[menu itemWithTitle:@"Check for Updates…"];
        TestController *controller=check.target;
        assert(controller.driver==updates && controller.starts==1 && check.action==@selector(checkForUpdates:));
        assert(menu.itemArray.lastObject==sounds && [menu itemAtIndex:3].separatorItem);
        checkOptions(menu,updates,controller);
        checkPlayback(panel,updates,check);
        puts("Offline update menu, settings, deferred prompts and release link OK");
    }
    return 0;
}
