#import <Cocoa/Cocoa.h>
#import "engine.h"
#import "art.h"

static NSString *titles[]={@"Winchester",@"SCSI Drive",@"Mainframe",@"Tape Unit",@"Dot Matrix"};
static NSString *specs[]={@"5.25 IN   /   FIXED DISK",@"3.5 IN   /   FAST SCSI",@"SYSTEM 360   /   PROCESSOR",@"9 TRACK   /   MAGNETIC TAPE",@"9 PIN   /   DOT MATRIX"};
static NSColor *color(unsigned rgb){
    return [NSColor colorWithSRGBRed:(rgb>>16)/255. green:((rgb>>8)&255)/255. blue:(rgb&255)/255. alpha:1];
}
#define R NSMakeRect
#define P NSMakePoint
#define ink 0x292b29
#define mint 0x9affc4
#define dim 0x68c995
static NSBezierPath *shape(NSRect r,float radius){
    return [NSBezierPath bezierPathWithRoundedRect:r xRadius:radius yRadius:radius];
}
static void box(NSRect r,float radius,unsigned rgb){
    [color(rgb) setFill]; [shape(r,radius) fill];
}
static void gradient(NSRect r,float radius,unsigned a,unsigned b){
    [[[NSGradient alloc] initWithStartingColor:color(a) endingColor:color(b)] drawInBezierPath:shape(r,radius) angle:90];
}
static void line(float x,float y,float u,float v,unsigned rgb,float width){
    [color(rgb) setStroke];
    NSBezierPath *path=[NSBezierPath bezierPath];
    [path moveToPoint:P(x,y)]; [path lineToPoint:P(u,v)]; path.lineWidth=width; [path stroke];
}
static NSDictionary *textStyle(float size,unsigned rgb,int face,float spacing){
    NSFont *f=[NSFont fontWithName:(face==0?@"HelveticaNeue-Bold":face==1?@"Menlo-Bold":@"Menlo") size:size];
    return @{NSFontAttributeName:f,NSForegroundColorAttributeName:color(rgb),NSKernAttributeName:@(spacing)};
}
static void label(NSString *s,float x,float y,float size,unsigned rgb,int face,float spacing,BOOL center){
    NSDictionary *attrs=textStyle(size,rgb,face,spacing);
    if(center) x-=[s sizeWithAttributes:attrs].width/2;
    [s drawAtPoint:P(x,y) withAttributes:attrs];
}
static CGFloat keyTitle(NSString *s,NSPoint center,NSDictionary *attrs,CGFloat prefix){
    NSFont *font=attrs[NSFontAttributeName];
    CGFloat x=center.x-([s sizeWithAttributes:attrs].width+prefix)*.5;
    CGFloat y=center.y-round(font.ascender)+font.capHeight*.5;
    [s drawAtPoint:P(x+prefix,y) withAttributes:attrs];
    return x;
}
static NSPoint key(NSRect r,BOOL active,BOOL orange,BOOL dark){
    box(NSOffsetRect(r,0,1.5),6,dark?0x555957:0xfffaec);
    box(r,6,dark?0x090b0c:0x282826);
    NSRect base=NSInsetRect(r,2,2);
    gradient(base,4,orange?0xcd5323:dark?0x474b4b:0xb6b2a6,orange?0x922e13:dark?0x1a1c1d:0x817e76);
    NSRect top=NSInsetRect(base,2,0);
    top.origin.y+=active?2:0;
    top.size.height-=6;
    box(top,4,orange?0xffab75:dark?0x787e7c:0xfffef5);
    top.origin.y+=1.5; top.size.height-=1.5;
    if(dark && !orange)
        gradient(top,4,active?0x303537:0x53585a,active?0x424749:0x383c3e);
    else
        gradient(top,4,orange?0xff8346:active?0xc5c1b4:0xf4f2e8,orange?0xf05a23:active?0xe0dccf:0xdcd9ce);
    return P(NSMidX(r),NSMidY(r)-2);
}
static void indicator(NSPoint center,BOOL lit,BOOL dark){
    NSRect lens=R(center.x-13,center.y-15,26,7);
    box(lens,2,dark?0x131516:0x30312d);
    if(lit) box(NSInsetRect(lens,1,1),1,0xff6927);
}
static BOOL isDark(NSView *view){
    return [[view.effectiveAppearance bestMatchFromAppearancesWithNames:@[NSAppearanceNameAqua,NSAppearanceNameDarkAqua]] isEqual:NSAppearanceNameDarkAqua];
}
static void faceplate(NSRect r,BOOL dark){
    NSGradient *finish=[[NSGradient alloc] initWithStartingColor:color(dark?0x363b3d:0xeeeadd) endingColor:color(dark?0x232627:0xd5d1c4)];
    [finish drawFromPoint:P(0,NSMinY(r)) toPoint:P(0,NSMaxY(r)) options:NSGradientDrawsBeforeStartingLocation|NSGradientDrawsAfterEndingLocation];
}
enum { rowActivity, rowVolume, rowPan, rowControls };
static int control(int row,int column){return 3+row*rowControls+column;}
static int rowY(int row){return 133+58*row;}
static BOOL isPan(int i){return i>=3 && (i-3)%rowControls==rowPan;}
static atomic_int *parameter(int i){
    if(i==0) return &audio.load;
    if(i==1) return &audio.fan;
    if(i==2) return &audio.volume;
    Channel *ch=&audio.strip[(i-3)/rowControls];
    switch((i-3)%rowControls){
        case rowActivity: return &ch->activity;
        case rowVolume: return &ch->volume;
        default: return &ch->pan;
    }
}
static int setting(int i){return atomic_load(parameter(i));}
static void adjust(int i,int n){atomic_store(parameter(i),MIN(100,MAX(isPan(i)?-100:0,n)));}
static NSRect track(int i){
    if(i<3){
        if(audio.mixing) return R(i==1?243:412,484,126,0);
        return R(44+178*i,484,130,0);
    }
    const int start[]={303,477,649};
    return R(start[(i-3)%rowControls],rowY((i-3)/rowControls),isPan(i)?76:101,0);
}
static CGFloat thumb(int i,NSRect r){
    float v=setting(i);
    return NSMinX(r)+r.size.width*(isPan(i)?(100+v)/200:v/100);
}
static void fader(int i,BOOL dark){
    NSRect r=track(i);
    int x=NSMinX(r),y=NSMinY(r),w=r.size.width,v=setting(i);
    BOOL pan=isPan(i);
    unsigned text=dark?0xf1eee3:ink;
    if(i<3) label(i==2?(audio.mixing?@"MASTER":@"VOLUME"):i?@"FAN":@"ACTIVITY",x-10,437,12,text,1,1,0);
    NSString *value=[NSString stringWithFormat:@"%d%%",v];
    if(pan) value=v?[NSString stringWithFormat:@"%@%d",v<0?@"L":@"R",abs(v)]:@"C";
    label(value,x+w+(i<3?-9:pan?28:35),i<3?436:y-9,13,text,1,0,1);
    int ticks=pan?10:20;
    for(int j=0;j<=ticks;j++){
        float a=x+w*(float)j/ticks;
        BOOL midpoint=pan && j==ticks/2;
        line(a,y-11,a,y-11-(midpoint?12:j%5?4:9),midpoint?0xf27035:dark?0xacb1ac:0x676960,midpoint?2:1);
    }
    box(R(x-10,y-3,w+20,9),4,dark?0x535857:0xfbf9ec);
    box(R(x-10,y-4,w+20,8),4,dark?0x121415:0x76766e);
    box(R(x-9,y-3,w+18,6),3,dark?0x080a0b:0x272824);
    float k=thumb(i,r);
    box(R(k-13,y-15,27,35),3,dark?0x151718:0xa4a196);
    box(R(k-13,y-17,26,35),3,dark?0x0d0e0e:0x181918);
    gradient(R(k-12,y-16,24,30),2,dark?0x777b79:0x555751,dark?0x414545:0x242623);
    line(k-10,y-15,k+10,y-15,dark?0xa9aca6:0x84857b,1);
    box(R(k-1.5,y-13,3,24),.5,pan?0xff8443:0xfff4d8);
}
static void storeMix(void){
    NSMutableArray *rows=[NSMutableArray array];
    for(int i=0;i<channels;i++){
        Channel *ch=&audio.strip[i];
        [rows addObject:@[@(atomic_load(&ch->model)),@(atomic_load(&ch->activity)),@(atomic_load(&ch->volume)),
                          @(atomic_load(&ch->enabled)),@(atomic_load(&ch->pan))]];
    }
    [NSUserDefaults.standardUserDefaults setObject:rows forKey:@"MixerRows"];
}
static void restoreMix(void){
    audio.linked=[NSUserDefaults.standardUserDefaults boolForKey:@"LinkedJobs"];
    NSArray *rows=[NSUserDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
    if(rows.count!=channels)return;
    for(int i=0;i<channels;i++){
        NSArray *row=rows[i];
        if(![row isKindOfClass:NSArray.class] || (row.count!=4 && row.count!=5))continue;
        int model=[row[0] intValue];
        if(model<0 || model>=count)continue;
        audio.strip[i].model=model;
        audio.strip[i].enabled=[row[3] boolValue];
        adjust(control(i,rowActivity),[row[1] intValue]);
        adjust(control(i,rowVolume),[row[2] intValue]);
        adjust(control(i,rowPan),row.count==5?[row[4] intValue]:0);
    }
}
@interface Panel : NSView <NSApplicationDelegate,NSMenuItemValidation>
@end
@implementation Panel {
    NSTimer *timer;
    int dragging, silentTicks, retryTicks;
    float phase,levels[channels];
    CGFloat grabOffset;
    Scope scope;
    BOOL failed, dark;
}
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)event{return YES;}
-(BOOL)mouseDownCanMoveWindow{return NO;}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender{return YES;}
-(void)applicationWillTerminate:(NSNotification*)note{shutdownAudio();}
-(void)viewDidChangeEffectiveAppearance{
    [super viewDidChangeEffectiveAppearance];
    self.needsDisplay=YES;
}
-(void)displayScope{
    int n=audio.selected;
    BOOL on=audio.playing;
    box(R(28,71,744,235),14,dark?0x565c5b:0xfffdf2);
    box(R(28,69,744,235),14,dark?0x111312:0x84847c);
    gradient(R(29,70,742,233),13,0x181b19,0x444540);
    box(R(38,79,724,215),9,0x090e0b);
    NSRect screen=R(41,82,718,209);
    [NSGraphicsContext saveGraphicsState];
    [shape(screen,8) addClip];
    gradient(screen,8,0x081d18,0x103126);
    for(int x=49;x<760;x+=18) line(x,82,x,291,0x193b30,.5);
    for(int y=91;y<291;y+=18) line(41,y,759,y,0x193b30,.5);
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,57,99);
    BOOL current=on && scope.model==n;
    float position=n==4?(current?scope.carriage:0):phase;
    drawMachine(c,n,position,current?scope.energy:0);
    CGContextRestoreGState(c);
    line(304,105,304,268,0x36634e,1);
    label([NSString stringWithFormat:@"UNIT  0%d",n+1],332,103,13,dim,1,1.5,0);
    NSString *status=failed?@"ERROR":on?@"RUNNING":@"STANDBY";
    box(R(642,108,7,7),1,on?mint:dim);
    label(status,658,103,13,on?mint:dim,1,1,0);
    CGContextSaveGState(c);
    CGContextSetShadowWithColor(c,CGSizeZero,6,color(0x318357).CGColor);
    label(titles[n],329,126,38,mint,1,-1.7,0);
    CGContextRestoreGState(c);
    label(specs[n],332,178,13,dim,2,1.1,0);
    for(int j=0;j<=40;j++) line(332+j*10,238,332+j*10,238+(j%5?2:5),0x48795f,1);
    NSBezierPath *wave=[NSBezierPath bezierPath];
    for(int j=0;j<=800;j++){
        float a=on && scope.model==n?scope.wave[j]:0;
        float y=238-29*tanhf(a*8);
        if(!j)[wave moveToPoint:P(332,y)];else [wave lineToPoint:P(332+j*.5,y)];
    }
    [color(0x357758) setStroke]; wave.lineWidth=3; [wave stroke];
    [color(mint) setStroke]; wave.lineWidth=1; [wave stroke];
    CGContextSetRGBFillColor(c,0,0,0,.13);
    for(int y=82;y<291;y+=3) CGContextFillRect(c,R(41,y,718,1));
    [NSGraphicsContext restoreGraphicsState];
}
-(void)meters{
    for(int i=0;i<channels;i++){
        int y=rowY(i);
        if(i) line(32,y-30,768,y-30,dark?0x1d2122:0xbab7ac,1);
        box(R(264,y-19,12,38),2,0x101a16);
        for(int j=0;j<7;j++){
            BOOL lit=audio.playing && audio.strip[i].enabled && levels[i]>(.003f*(1<<j));
            box(R(266,y+13-5*j,8,3),.5,lit?(j==6?0xff843e:mint):0x284639);
        }
    }
}
-(void)mixer{
    unsigned text=dark?0xf1eee3:ink;
    BOOL linked=audio.linked;
    box(R(31,68,738,33),5,0x0b211b);
    label(failed?@"ERROR":audio.playing?@"LIVE":@"IDLE",46,76,13,mint,1,1.3,0);
    NSString *source=linked?@"IN SEQUENCE":@"SOURCE";
    if(linked && audio.playing && scope.jobNumber){
        NSString *stages[]={@"SEEK",@"SEEK",@"COMPUTE",@"TAPE",@"PRINT"};
        source=[NSString stringWithFormat:@"JOB %02d  %@",scope.jobNumber,scope.jobRow?stages[scope.jobModel]:@"WAIT"];
    }
    label(source,119,76,13,dim,1,1,0);
    label(@"ACTIVITY",293,76,13,dim,1,1.3,0);
    label(@"VOLUME",467,76,13,dim,1,1.3,0);
    label(@"L   PAN   R",638,76,13,dim,1,1.3,0);
    for(int i=0;i<channels;i++){
        int y=rowY(i);
        Channel *ch=&audio.strip[i];
        BOOL enabled=ch->enabled;
        BOOL working=linked && audio.playing && scope.jobRow==i+1 && scope.jobModel==ch->model;
        NSPoint center=key(R(33,y-21,68,42),enabled,NO,dark);
        box(R(center.x-23,center.y-4.5,9,9),4.5,!enabled?0x202622:working?0x69ff9f:0xff6927);
        keyTitle(enabled?@"ON":@"OFF",P(center.x+8,center.y),textStyle(14,text,1,0),0);
        box(R(110,y-20,143,40),5,dark?0x515655:0xfff9ea);
        box(R(110,y-21,143,40),5,working?dim:0x101713);
        box(R(112,y-19,139,36),4,0x102a21);
        label(titles[ch->model],120,y-11,15,enabled?mint:dim,1,-.4,0);
        line(229,y-3,235,y+2,dim,2);
        line(235,y+2,241,y-3,dim,2);
        for(int j=0;j<rowControls;j++)fader(control(i,j),dark);
    }
    [self meters];
    NSPoint back=key(R(32,434,88,74),NO,NO,dark);
    CGFloat x=keyTitle(@"Single",back,textStyle(16,text,0,0),12);
    line(x+5,back.y-5,x,back.y,text,2);
    line(x,back.y,x+5,back.y+5,text,2);
    NSPoint link=key(R(125,434,95,74),linked,NO,dark);
    indicator(link,linked,dark);
    keyTitle(@"Link jobs",P(link.x,link.y+8),textStyle(15,text,0,0),0);
}
-(void)single{
    unsigned text=dark?0xf1eee3:ink;
    [self displayScope];
    for(int j=0;j<=count;j++){
        BOOL active=audio.selected==j;
        NSPoint center=key(R(32+123*j,328,120,68),active,NO,dark);
        if(j==count){
            for(int k=0;k<3;k++) {
                CGFloat x=center.x+10*(k-1);
                line(x,center.y-18,x,center.y-5,text,1.5);
                box(R(x-3,center.y-(k==1?11:16),6,4),1,0xe95722);
            }
        }else indicator(center,active,dark);
        keyTitle(j==count?@"Mixer":titles[j],P(center.x,center.y+8),textStyle(15,text,0,-.3),0);
    }
    fader(0,dark);
}
-(void)drawRect:(NSRect)dirty{
    dark=isDark(self);
    unsigned text=dark?0xf1eee3:ink;
    if(!audio.mixing && NSContainsRect(R(40,81,720,211),dirty)){ [self displayScope]; return; }
    faceplate(self.bounds,dark);
    if(audio.mixing && NSContainsRect(R(262,108,16,280),dirty)){ [self meters]; return; }
    CGFloat logo=(self.window.styleMask&NSWindowStyleMaskFullScreen)?34:110;
    for(int j=0;j<4;j++){
        float x=logo+j*8;
        line(x,45,x+10,21,0xe95722,5.5);
    }
    label(@"Machine Noise",logo+48,16,27,text,0,-1,0);
    label(@"MN–05",529,25,15,text,1,1.2,0);
    for(int j=0;j<19;j++){
        box(R(610+j*8.5,23,4.5,24),2,dark?0x565c5b:0xfffdf2);
        box(R(610+j*8.5,21.5,4.5,24),2,dark?0x101213:0x373932);
    }
    if(audio.mixing) [self mixer]; else [self single];
    line(31,415,769,415,dark?0x151818:0xaaa89d,1);
    line(31,416,769,416,dark?0x484c4d:0xfbf8eb,1);
    fader(1,dark); fader(2,dark);
    BOOL on=audio.playing;
    NSPoint center=key(R(570,434,200,74),on,YES,dark);
    CGFloat x=keyTitle(on?@"STOP":@"START",center,textStyle(21,ink,0,.6),27);
    if(on) box(R(x,center.y-8,16,16),1,ink);
    else{
        NSBezierPath *play=[NSBezierPath bezierPath];
        [play moveToPoint:P(x,center.y-10)]; [play lineToPoint:P(x+16,center.y)]; [play lineToPoint:P(x,center.y+10)];
        [play closePath]; [color(ink) setFill]; [play fill];
    }
}
-(void)connectAudio{
    silentTicks=0;
    failed=!ensureAudio();
    retryTicks=failed?20:0;
    self.needsDisplay=YES;
}
-(void)tick{
    if(audio.queue){
        if(atomic_exchange(&audio.refilled,false)) silentTicks=0;
        else silentTicks++;
        if(audio.queueError || silentTicks>=15){
            disposeQueue();
            if(audio.playing){
                failed=YES;
                retryTicks=5;
                self.needsDisplay=YES;
            }
        }
    }
    if(!audio.playing && (!audio.queue || (!audio.click && audio.quiet))){
        shutdownAudio();
        [timer invalidate]; timer=nil;
        phase=0;
        memset(levels,0,sizeof levels);
        self.needsDisplay=YES;
        return;
    }
    if(!audio.queue){
        if(--retryTicks<=0) [self connectAudio];
        return;
    }
    if(!audio.playing || !(self.window.occlusionState & NSWindowOcclusionStateVisible))return;
    int lastRow=scope.jobRow,lastNumber=scope.jobNumber;
    os_unfair_lock_lock(&audio.lock);
    scope=audio.scope;
    os_unfair_lock_unlock(&audio.lock);
    if(audio.mixing){
        for(int i=0;i<channels;i++)levels[i]=fmaxf(scope.peaks[i],levels[i]*.82f);
        if(audio.linked && (scope.jobRow!=lastRow || scope.jobNumber!=lastNumber))
            [self setNeedsDisplayInRect:R(31,68,245,325)];
        else [self setNeedsDisplayInRect:R(264,110,12,276)];
        return;
    }
    if(scope.model!=4) phase=fmodf(phase+.32f*(scope.model==3?scope.energy:scope.speed),2*M_PI);
    [self setNeedsDisplayInRect:R(41,82,718,209)];
}
-(void)sound:(int)kind{
    if(![NSUserDefaults.standardUserDefaults boolForKey:@"MuteControls"] && audio.volume>0) audio.click=kind;
    if(!timer && (audio.click || audio.playing)){
        [self connectAudio];
        timer=[NSTimer timerWithTimeInterval:1./20 target:self selector:@selector(tick) userInfo:nil repeats:YES];
        [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    }
    self.needsDisplay=YES;
}
-(void)toggleSounds:(NSMenuItem*)sender{
    sender.state=!sender.state;
    [NSUserDefaults.standardUserDefaults setBool:!sender.state forKey:@"MuteControls"];
    [self sound:1];
}
-(void)toggle{
    audio.playing=!audio.playing;
    [self sound:2];
}
-(void)select:(int)n{
    if(n<count) audio.selected=n;
    audio.mixing=n==count;
    dragging=0;
    [self removeAllToolTips];
    if(audio.mixing){
        [self addToolTipRect:R(125,434,95,74) owner:@"Link jobs (L) makes enabled machines take turns computing, seeking and printing. Switch it off to let them work independently." userData:NULL];
        [self addToolTipRect:R(636,106,134,290) owner:@"Drag left or right to position a machine. Double-click its fader to center it." userData:NULL];
    }
    [self sound:1];
}
-(void)toggleJobs:(id)sender{
    audio.linked=!audio.linked;
    scope.jobRow=scope.jobNumber=0;
    [NSUserDefaults.standardUserDefaults setBool:audio.linked forKey:@"LinkedJobs"];
    [self sound:2];
}
-(BOOL)validateMenuItem:(NSMenuItem*)item{
    if(item.action==@selector(toggleMixer:)){
        item.state=audio.mixing;
        return YES;
    }
    if(item.action==@selector(toggleJobs:)) item.state=audio.linked;
    return item.action==@selector(toggleSounds:) || audio.mixing;
}
-(void)toggleMixer:(id)sender{[self select:audio.mixing?audio.selected:count];}
-(void)positionChannels:(NSMenuItem*)item{
    const int positions[]={-55,55,26,-26,0};
    int slot=0;
    BOOL centerUsed=NO;
    for(int i=0;i<channels;i++){
        Channel *ch=&audio.strip[i];
        BOOL center=ch->model==2 && !centerUsed;
        ch->pan=(!item.tag || center)?0:positions[slot++];
        if(center)centerUsed=YES;
    }
    storeMix();
    [self sound:1];
}
-(void)assign:(NSMenuItem*)item{
    audio.strip[item.tag/count].model=item.tag%count;
    [self sound:1];
    storeMix();
}
-(void)choose:(int)i{
    NSMenu *menu=[NSMenu new];
    for(int j=0;j<count;j++){
        NSMenuItem *item=[menu addItemWithTitle:titles[j] action:@selector(assign:) keyEquivalent:@""];
        item.tag=i*count+j;
        item.target=self;
        item.state=audio.strip[i].model==j;
    }
    [self sound:1];
    [menu popUpMenuPositioningItem:nil atLocation:P(110,rowY(i)+19) inView:self];
}
-(void)mouseDragged:(NSEvent*)e{
    if(!dragging)return;
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    int i=dragging-1,old=setting(i);
    NSRect r=track(i);
    float fraction=(p.x-grabOffset-NSMinX(r))/r.size.width;
    int value=isPan(i)?lround(fraction*200)-100:lround(fraction*100);
    adjust(i,isPan(i) && abs(value)<4?0:value);
    if(old/10!=setting(i)/10) [self sound:3];
    self.needsDisplay=YES;
}
-(void)mouseUp:(NSEvent*)e{
    if(dragging>3)storeMix();
    dragging=0;
}
-(void)mouseDown:(NSEvent*)e{
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    if(p.y<68){ [self.window performWindowDragWithEvent:e]; return; }
    if(NSPointInRect(p,R(570,434,200,74))){ [self toggle]; return; }
    if(audio.mixing){
        if(NSPointInRect(p,R(32,434,88,74))){ [self select:audio.selected]; return; }
        if(NSPointInRect(p,R(125,434,95,74))){ [self toggleJobs:nil]; return; }
        for(int i=0;i<channels;i++){
            int y=rowY(i);
            if(NSPointInRect(p,R(33,y-21,68,42))){
                audio.strip[i].enabled=!audio.strip[i].enabled;
                [self sound:2];
                storeMix();
                return;
            }
            if(NSPointInRect(p,R(110,y-21,143,40))){ [self choose:i]; return; }
        }
    }else if(NSPointInRect(p,R(31,328,738,68))){
        [self select:(int)(p.x-31)/123];
        return;
    }
    for(int i=audio.mixing?1:0;i<(audio.mixing?control(channels,0):3);i++){
        NSRect r=track(i);
        if(NSPointInRect(p,NSInsetRect(r,-16,-23))){
            if(isPan(i) && e.clickCount==2){
                adjust(i,0);
                [self sound:3];
                storeMix();
                return;
            }
            CGFloat offset=p.x-thumb(i,r);
            grabOffset=fabs(offset)<=13?offset:0;
            dragging=i+1;
            [self mouseDragged:e];
            return;
        }
    }
}
-(void)keyDown:(NSEvent*)e{
    if(!e.charactersIgnoringModifiers.length)return;
    unichar k=[e.charactersIgnoringModifiers characterAtIndex:0];
    if(k==' '){if(!e.isARepeat)[self toggle];}
    else if(k>='1' && k<='5') [self select:k-'1'];
    else if(k=='m'){if(!e.isARepeat)[self toggleMixer:nil];}
    else if(k=='l' && audio.mixing){if(!e.isARepeat)[self toggleJobs:nil];}
    else if(k==NSLeftArrowFunctionKey||k==NSRightArrowFunctionKey){
        if(!audio.mixing){ adjust(0,setting(0)+(k==NSLeftArrowFunctionKey?-5:5)); [self sound:3]; }
    }else if(k==NSDownArrowFunctionKey||k==NSUpArrowFunctionKey){
        adjust(2,setting(2)+(k==NSDownArrowFunctionKey?-5:5)); [self sound:3];
    }else [super keyDown:e];
}
@end

static NSRect fittedPanel(NSSize size,BOOL fullscreen,NSEdgeInsets safe){
    CGFloat x=0,y=0;
    if(fullscreen){
        CGFloat margin=MIN(size.width,size.height)*.045;
        x=MAX(margin,MAX(safe.left,safe.right));
        y=MAX(margin,MAX(safe.top,safe.bottom));
    }
    CGFloat scale=MIN((size.width-2*x)/800,(size.height-2*y)/536);
    return R((size.width-800*scale)/2,(size.height-536*scale)/2,800*scale,536*scale);
}
static void rackHandle(CGFloat x,BOOL dark){
    for(int j=0;j<2;j++){
        CGFloat y=j?503:33;
        box(R(x-7,y-6,14,14),7,dark?0x494f50:0xfffcf0);
        box(R(x-7,y-7,14,14),7,dark?0x151819:0x77786f);
        gradient(R(x-5.5,y-5.5,11,11),5.5,dark?0x656b6d:0xd4d1c6,dark?0x383c3d:0x989990);
        line(x-2.5,y+2.5,x+2.5,y-2.5,dark?0x181b1b:0x5c5c56,1.6);
    }
    box(R(x-16,102,32,335),9,dark?0x545959:0xfffbee);
    box(R(x-16,100,32,335),9,dark?0x0d1010:0x656660);
    gradient(R(x-14,102,28,330),7,0x151819,0x373a39);
    box(R(x-10,109,20,317),6,0x090b0c);
    gradient(R(x-10,106,20,315),6,0x585c5c,0x252728);
    box(R(x-9,109,18,307),5,0x343839);
    line(x-7,117,x-7,408,0x46494a,1);
}
@interface Cabinet : NSView <NSWindowDelegate>
@end
@implementation Cabinet
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return YES;}
-(NSApplicationPresentationOptions)window:(NSWindow*)window willUseFullScreenPresentationOptions:(NSApplicationPresentationOptions)options{
    return options|NSApplicationPresentationAutoHideToolbar;
}
-(void)layout{
    [super layout];
    NSView *panel=self.subviews.firstObject;
    BOOL full=(self.window.styleMask&NSWindowStyleMaskFullScreen)!=0;
    panel.frame=fittedPanel(self.bounds.size,full,self.safeAreaInsets);
    panel.bounds=R(0,0,800,536);
    panel.needsDisplay=YES;
    self.needsDisplay=YES;
}
-(void)viewDidChangeEffectiveAppearance{
    [super viewDidChangeEffectiveAppearance];
    self.needsDisplay=YES;
}
-(void)drawRect:(NSRect)dirty{
    NSRect frame=self.subviews.firstObject.frame;
    BOOL dark=isDark(self);
    faceplate(frame,dark);
    CGFloat scale=NSWidth(frame)/800;
    if(scale<=0 || NSMinX(frame)<55*scale)return;
    [NSGraphicsContext saveGraphicsState];
    CGContextRef context=NSGraphicsContext.currentContext.CGContext;
    CGContextTranslateCTM(context,NSMinX(frame),NSMinY(frame));
    CGContextScaleCTM(context,scale,scale);
    CGFloat inset=MIN(60,NSMinX(frame)*.5/scale);
    rackHandle(-inset,dark);
    rackHandle(800+inset,dark);
    [NSGraphicsContext restoreGraphicsState];
}
@end

static void applyTheme(NSInteger theme){
    NSApp.appearance=theme==1?[NSAppearance appearanceNamed:NSAppearanceNameAqua]:
        theme==2?[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]:nil;
}

@interface ThemeMenu : NSMenu
@end
@implementation ThemeMenu
-(instancetype)init{
    if((self=[super initWithTitle:@"Appearance"])){
        for(NSString *name in @[@"Follow System",@"Light",@"Dark"]){
            NSMenuItem *item=[self addItemWithTitle:name action:@selector(selectTheme:) keyEquivalent:@""];
            item.target=self;
            item.tag=self.numberOfItems-1;
        }
        NSInteger theme=[NSUserDefaults.standardUserDefaults integerForKey:@"PanelTheme"];
        applyTheme(theme);
        [self itemWithTag:theme].state=NSControlStateValueOn;
    }
    return self;
}
-(void)selectTheme:(NSMenuItem*)sender{
    for(NSMenuItem *item in self.itemArray) item.state=item==sender;
    [NSUserDefaults.standardUserDefaults setInteger:sender.tag forKey:@"PanelTheme"];
    applyTheme(sender.tag);
}
@end

int main(int argc,const char *argv[]){
    @autoreleasepool {
        seedBanks();
        restoreMix();
        NSApplication *app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        app.applicationIconImage=[NSImage imageWithSize:NSMakeSize(128,128) flipped:YES drawingHandler:^BOOL(NSRect r){
            gradient(R(9,9,110,110),24,0xf4f0e3,0xbebaaa);
            box(R(17,18,94,71),13,ink);
            box(R(20,21,88,65),10,0x0b211b);
            for(int i=0;i<4;i++) line(36+i*13,72,52+i*13,35,mint,9);
            for(int i=0;i<8;i++) box(R(25+i*6,96,3,13),1.5,ink);
            box(R(81,95,23,15),3,0x80361e);
            box(R(81,95,23,12),3,0xff6927);
            return YES;
        }];
        NSRect bounds=R(0,0,800,536);
        Panel *panel=[[Panel alloc] initWithFrame:bounds];
        panel.clipsToBounds=YES;
        app.delegate=panel;
        NSWindow *window=[[NSWindow alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskResizable|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskFullSizeContentView backing:NSBackingStoreBuffered defer:NO];
        window.title=@"Machine Noise";
        window.titleVisibility=NSWindowTitleHidden;
        window.titlebarAppearsTransparent=YES;
        window.releasedWhenClosed=NO;
        window.contentMinSize=NSMakeSize(640,428.8);
        window.contentAspectRatio=bounds.size;
        window.toolbar=[[NSToolbar alloc] initWithIdentifier:@"WindowControls"];
        window.toolbarStyle=NSWindowToolbarStyleUnified;
        window.titlebarSeparatorStyle=NSTitlebarSeparatorStyleNone;
        Cabinet *cabinet=[[Cabinet alloc] initWithFrame:bounds];
        window.contentView=cabinet;
        window.delegate=cabinet;
        [window.contentView addSubview:panel];
        [window makeFirstResponder:panel];
        [window center];
        NSMenu *menu=[NSMenu new];
        NSMenu *mainMenu=[NSMenu new];
        [mainMenu addItemWithTitle:@"" action:nil keyEquivalent:@""].submenu=menu;
        [mainMenu addItemWithTitle:@"Appearance" action:nil keyEquivalent:@""].submenu=[ThemeMenu new];
        NSMenu *mixer=[NSMenu new];
        [mainMenu addItemWithTitle:@"Mixer" action:nil keyEquivalent:@""].submenu=mixer;
        [mixer addItemWithTitle:@"Show Mixer" action:@selector(toggleMixer:) keyEquivalent:@"m"].keyEquivalentModifierMask=0;
        [mixer addItemWithTitle:@"Link Jobs" action:@selector(toggleJobs:) keyEquivalent:@"l"].keyEquivalentModifierMask=0;
        [mixer addItem:NSMenuItem.separatorItem];
        [mixer addItemWithTitle:@"Spread Channels" action:@selector(positionChannels:) keyEquivalent:@""].tag=1;
        [mixer addItemWithTitle:@"Center All Channels" action:@selector(positionChannels:) keyEquivalent:@""];
        for(NSMenuItem *item in mixer.itemArray) if(!item.separatorItem) item.target=panel;
        NSMenuItem *sounds=[menu addItemWithTitle:@"Control Sounds" action:@selector(toggleSounds:) keyEquivalent:@""];
        sounds.target=panel;
        sounds.state=![NSUserDefaults.standardUserDefaults boolForKey:@"MuteControls"];
        [menu addItem:NSMenuItem.separatorItem];
        [menu addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
        [menu addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
        [menu addItemWithTitle:@"Quit Machine Noise" action:@selector(terminate:) keyEquivalent:@"q"];
        app.mainMenu=mainMenu;
        [window makeKeyAndOrderFront:nil];
        [app activateIgnoringOtherApps:YES];
        [app run];
    }
    return 0;
}
