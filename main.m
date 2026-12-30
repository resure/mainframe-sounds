#import <Cocoa/Cocoa.h>
#import "engine.h"
#ifdef MAINFRAME_UPDATES
#import "updates.h"
#endif
#import "art.h"
#import "cabinets.h"
#import "cutaway_art.h"

static NSString *titles[count]={@"Winchester",@"SCSI Drive",@"Processor",@"Tape Unit",@"Dot Matrix",@"Card Reader",@"Relay Bank"};
static NSString *stages[count]={@"SEEK",@"TRANSFER",@"COMPUTE",@"TRANSPORT",@"PRINT",@"READ",@"SWITCH"};
static NSColor *color(unsigned rgb){
    return [NSColor colorWithSRGBRed:(rgb>>16)/255. green:((rgb>>8)&255)/255. blue:(rgb&255)/255. alpha:1];
}
#define R NSMakeRect
#define P NSMakePoint
#define ink 0x292b29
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
static void indicator(NSPoint center,unsigned light,BOOL dark){
    NSRect lens=R(center.x-13,center.y-15,26,7);
    box(lens,2,dark?0x131516:0x30312d);
    if(light)box(NSInsetRect(lens,1,1),1,light);
}
static BOOL isDark(NSView *view){
    return [[view.effectiveAppearance bestMatchFromAppearancesWithNames:@[NSAppearanceNameAqua,NSAppearanceNameDarkAqua]] isEqual:NSAppearanceNameDarkAqua];
}
static void faceplate(NSRect r,BOOL dark){
    NSGradient *finish=[[NSGradient alloc] initWithStartingColor:color(dark?0x363b3d:0xeeeadd) endingColor:color(dark?0x232627:0xd5d1c4)];
    [finish drawFromPoint:P(0,NSMinY(r)) toPoint:P(0,NSMaxY(r)) options:NSGradientDrawsBeforeStartingLocation|NSGradientDrawsAfterEndingLocation];
}
enum { rowFrequency, rowActivity, rowVolume, rowPan, rowControls };
enum { intensityControl, fanControl, masterControl, globalControls };
enum { panelWidth=1000, panelHeight=720, compactWidth=390, compactHeight=144 };
static NSString *rowNames[rowControls]={@"FREQUENCY",@"ACTIVITY",@"VOLUME",@"PAN"};
static BOOL compact;
static NSRect panelBounds(void){return compact?R(0,0,compactWidth,compactHeight):R(0,0,panelWidth,panelHeight);}
static void drawActivityLamp(BOOL on,BOOL dark){
    NSRect rim=R(5,5,14,14),lens=R(7.5,7.5,9,9);
    gradient(rim,7,dark?0x131616:0x8d897c,dark?0x5c6261:0xfffdf5);
    box(NSInsetRect(rim,1,1),6,0x111412);
    if(on){
        NSColor *glow=color(phosphor.glow);
        NSGradient *halo=[[NSGradient alloc] initWithStartingColor:[glow colorWithAlphaComponent:.45]
                                                      endingColor:[glow colorWithAlphaComponent:0]];
        NSPoint center=P(12,12);
        [halo drawFromCenter:center radius:3 toCenter:center radius:11 options:0];
    }
    gradient(lens,4.5,on?0xadffe0:0x1c4b42,on?phosphor.glow:0x0a1615);
    box(R(NSMinX(lens)+2,NSMinY(lens)+1.5,4,1.5),.75,on?0xfffeed:0x326659);
}
static NSRect displayGlass(void){return R(37,75,926,408);}
static NSRect jobLabel(void){return R(54,91,892,50);}
static const int cabinetColumn[count]={
    [cardReader]=0,[relayComputer]=1,[winchester]=2,[mainframe]=3,
    [scsiDrive]=4,[tapeUnit]=5,[dotMatrix]=6
};
static NSRect channelKey(int i){
    int col=cabinetColumn[slotModel[i]];
    return R(31+128*col+(col>3?48:0),508,col==3?170:122,82);
}
static NSRect channelDisplay(int i){
    NSRect key=channelKey(i);
    return R(NSMinX(key),69,NSWidth(key),117);
}
static NSRect meterStrip(int i){
    NSRect r=channelDisplay(i);
    return R(NSMidX(r)-30,NSMaxY(r)-23,86,12);
}
static int litBars(float level){
    int n=0;
    while(n<11 && level>.002f*exp2f(n*.68f))n++;
    return n;
}
static NSRect compactKey(void){return compact?R(16,64,56,64):R(31,618,60,74);}
static NSRect endSoloKey(void){return R(98,618,72,74);}
static NSRect mixerKey(void){return audio.solo?R(177,618,60,74):R(98,618,139,74);}
static NSRect powerKey(void){return compact?R(274,64,100,64):R(756,618,213,74);}
static NSRect lampFrame(CGFloat center){
    CGFloat scale=MIN(1,center/18);
    CGFloat x=NSMaxX(powerKey())-(compact?268:381)*scale;
    return R(x,center-12*scale,24*scale,24*scale);
}
static int firstControl(void){return compact?masterControl:intensityControl;}
static NSSize panelSize(NSSize available){
    NSSize size=panelBounds().size;
    CGFloat scale=MAX(.78,MIN(1,MIN((available.width-30)/size.width,(available.height-30)/size.height)));
    return NSMakeSize(size.width*scale,size.height*scale);
}
static void configureWindow(NSWindow *window){
    NSSize size=panelBounds().size;
    window.contentMinSize=NSMakeSize(size.width*.78,size.height*.78);
    window.contentAspectRatio=size;
}
static int control(int row,int column){return globalControls+row*rowControls+column;}
static BOOL isPan(int i){return i>=globalControls && (i-globalControls)%rowControls==rowPan;}
static atomic_int *parameter(int i){
    if(i==intensityControl) return &audio.intensity;
    if(i==fanControl) return &audio.fan;
    if(i==masterControl) return &audio.volume;
    Channel *ch=&audio.strip[(i-globalControls)/rowControls];
    switch((i-globalControls)%rowControls){
        case rowFrequency: return &ch->frequency;
        case rowActivity: return &ch->activity;
        case rowVolume: return &ch->volume;
        default: return &ch->pan;
    }
}
static int setting(int i){return atomic_load(parameter(i));}
static void adjust(int i,int n){atomic_store(parameter(i),MIN(100,MAX(isPan(i)?-100:0,n)));}
static void restoreRoom(NSUserDefaults *prefs){
    if([prefs objectForKey:@"Intensity"])adjust(intensityControl,(int)[prefs integerForKey:@"Intensity"]);
    if([prefs objectForKey:@"Fan"])adjust(fanControl,(int)[prefs integerForKey:@"Fan"]);
}
static NSRect track(int i){
    if(compact && i==masterControl)return R(101,109,144,0);
    if(i<globalControls)return R(272+i*165,668,120,0);
    int n=i-globalControls;
    return R(NSMidX(channelKey(n/rowControls))-44,241+77*(n%rowControls),88,0);
}
static CGFloat thumb(int i,NSRect r){
    float v=setting(i);
    return NSMinX(r)+r.size.width*(isPan(i)?(100+v)/200:v/100);
}
static void fader(int i,BOOL dark){
    NSRect r=track(i);
    int x=NSMinX(r),y=NSMinY(r),w=r.size.width,v=setting(i);
    BOOL pan=isPan(i),small=i>=globalControls;
    unsigned text=dark?0xf1eee3:ink;
    NSString *globals[]={@"INTENSITY",@"FAN",compact?@"VOLUME":@"MASTER"};
    NSString *name=i>=globalControls?rowNames[(i-globalControls)%rowControls]:globals[i];
    NSString *value=[NSString stringWithFormat:@"%d%%",v];
    if(pan) value=v?[NSString stringWithFormat:@"%@%d",v<0?@"L":@"R",abs(v)]:@"C";
    label(name,x-10,y-(small?46:47),12,text,1,small?.3:1,0);
    NSDictionary *style=textStyle(13,text,1,0);
    [value drawAtPoint:P(x+w+10-[value sizeWithAttributes:style].width,y-(small?47:48)) withAttributes:style];
    int ticks=small?10:20;
    for(int j=0;j<=ticks;j++){
        float a=x+w*(float)j/ticks;
        BOOL midpoint=pan && j==ticks/2;
        float base=y-11;
        line(a,base,a,base-(midpoint?10:j%5?4:8),midpoint?0xf27035:dark?0xacb1ac:0x676960,midpoint?2:1);
    }
    box(R(x-10,y-3,w+20,9),4,dark?0x535857:0xfbf9ec);
    box(R(x-10,y-4,w+20,8),4,dark?0x121415:0x76766e);
    box(R(x-9,y-3,w+18,6),3,dark?0x080a0b:0x272824);
    float k=thumb(i,r);
    if(small){
        box(R(k-10,y-15,21,34),2,dark?0x151718:0xa4a196);
        box(R(k-10,y-17,20,34),2,0x101211);
        gradient(R(k-9,y-16,18,30),1.5,dark?0x777b79:0x595a54,0x303331);
        line(k-8,y-15,k+8,y-15,dark?0xa9aca6:0x96958e,1);
        box(R(k-1.5,y-13,3,24),.5,pan?0xff8443:0xfff4d8);
        return;
    }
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
        [rows addObject:@[@(slotModel[i]),@(atomic_load(&ch->activity)),@(atomic_load(&ch->volume)),
                          @(atomic_load(&ch->enabled)),@(atomic_load(&ch->pan)),@(atomic_load(&ch->frequency))]];
    }
    [NSUserDefaults.standardUserDefaults setObject:rows forKey:@"MixerRows"];
}
static void restoreMix(NSArray *rows,NSNumber *linked){
    audio.linked=linked?linked.boolValue:YES;
    if(rows.count!=5 && rows.count!=channels)return;
    BOOL seen[channels]={NO};
    int active=0;
    for(NSArray *row in rows){
        if(![row isKindOfClass:NSArray.class] || row.count<4 || row.count>6)continue;
        int i=slotForModel([row[0] intValue]);
        if(i<0 || (seen[i] && (audio.strip[i].enabled || ![row[3] boolValue])))continue;
        seen[i]=YES;
        audio.strip[i].enabled=[row[3] boolValue];
        adjust(control(i,rowActivity),[row[1] intValue]);
        adjust(control(i,rowVolume),[row[2] intValue]);
        adjust(control(i,rowPan),row.count>=5?[row[4] intValue]:0);
        if(row.count==6)adjust(control(i,rowFrequency),[row[5] intValue]);
        if(audio.strip[i].enabled)active++;
    }
    for(int i=0;i<channels;i++)if(!seen[i]){
        BOOL newUnit=rows.count==5 && slotModel[i]>=cardReader;
        audio.strip[i].enabled=newUnit && audio.linked && active>1;
    }
}
static BOOL audible(int i){
    int solo=audio.solo;
    return solo?solo==i+1:audio.strip[i].enabled;
}
static const CGFloat cabinetScale=.90;
enum { cabinetGap=18, shelfY=397, busY=439 };
static NSSize cabinetCanvas(int model){
    return NSMakeSize(cabinetSize[model].width,cabinetSize[model].height+cabinetSize[model].paper+5);
}
static NSRect cabinetFrame(int model){
    CGFloat total=(count-1)*cabinetGap,left=cabinetColumn[model]*cabinetGap;
    for(int i=0;i<count;i++){
        CGFloat width=cabinetSize[i].width*cabinetScale;
        total+=width;
        if(cabinetColumn[i]<cabinetColumn[model])left+=width;
    }
    NSSize size=cabinetCanvas(model);
    CGFloat w=size.width*cabinetScale,h=size.height*cabinetScale;
    return R((panelWidth-total)/2+left,shelfY-h,w,h);
}
static CGFloat cabinetCenter(int model){return NSMidX(cabinetFrame(model));}
static NSRect cabinetTarget(int row){return NSInsetRect(cabinetFrame(slotModel[row]),-3,-3);}
static NSRect unitBounds(int model){
    NSRect r=NSIntegralRect(NSInsetRect(cabinetFrame(model),-8,-8));
    r.size.height=busY+11-NSMinY(r);
    return r;
}
static NSRect linkBounds(int model){
    CGFloat x=cabinetCenter(model),cpu=cabinetCenter(mainframe);
    return NSIntegralRect(R(MIN(x,cpu)-11,shelfY-2,fabs(x-cpu)+22,busY+13-shelfY));
}
static NSRect busBounds(void){
    return NSUnionRect(linkBounds(cardReader),linkBounds(dotMatrix));
}
static NSString *unitNumber(int i){
    return [NSString stringWithFormat:@"%02d",i+1];
}
#import "unit_keys.h"
#import "cutaway.h"

static NSImage *raster(NSSize size,void (^paint)(CGContextRef)){
    NSBitmapImageRep *bitmap=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
        pixelsWide:2*size.width pixelsHigh:2*size.height bitsPerSample:8 samplesPerPixel:4
        hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextTranslateCTM(c,0,size.height*2);
    CGContextScaleCTM(c,2,-2);
    paint(c);
    [NSGraphicsContext restoreGraphicsState];
    bitmap.size=size;
    NSImage *image=[[NSImage alloc] initWithSize:size];
    [image addRepresentation:bitmap];
    return image;
}
@interface Panel : NSView <NSApplicationDelegate,NSMenuItemValidation>
@end
@implementation Panel {
#ifdef MAINFRAME_UPDATES
    MainframeUpdates *updates;
#endif
    NSTimer *timer;
    int dragging, silentTicks, retryTicks, selectedUnit, lastDial;
    unsigned litKeys;
    float phase[channels],levels[channels],glow[channels];
    NSImage *unitsAtRest[channels];
    int cachedActivity[channels];
    NSString *unitHints[channels],*cabinetHints[channels];
    NSToolTipTag lampTip;
    CGFloat grabOffset;
    DialDrag dialDrag;
    int scrollControl;
    CGFloat scrollRemainder;
    Scope scope;
    BOOL failed, dark, advanced, returnToCompact;
    NSRect regularFrame, compactFrame;
}
-(instancetype)initWithFrame:(NSRect)frame{
    if((self=[super initWithFrame:frame])){
        self.clipsToBounds=YES;
    }
    return self;
}
-(BOOL)isFlipped{return YES;}
-(int)cutawayRow{return advanced || compact?-1:selectedUnit-1;}
-(BOOL)isOpaque{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)event{return YES;}
-(BOOL)mouseDownCanMoveWindow{return NO;}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender{return YES;}
#ifdef MAINFRAME_UPDATES
-(void)applicationDidFinishLaunching:(NSNotification *)note{
    updates=[[MainframeUpdates alloc] initWithMenu:NSApp.mainMenu.itemArray.firstObject.submenu];
}
#endif
-(void)applicationWillTerminate:(NSNotification*)note{shutdownAudio();}
-(void)viewDidChangeEffectiveAppearance{
    [super viewDidChangeEffectiveAppearance];
    self.needsDisplay=YES;
}
-(NSRect)activityLamp{
    NSWindow *window=self.window;
    NSButton *close=[window standardWindowButton:NSWindowCloseButton];
    if(close && !(window.styleMask&NSWindowStyleMaskFullScreen)){
        CGFloat center=NSMidY([self convertRect:close.bounds fromView:close]);
        if(center>0 && center<42)return lampFrame(center);
    }
    return lampFrame(compact?28:34);
}
-(BOOL)working:(int)row{
    if(!audio.playing || !audible(row))return NO;
    if(audio.linked && !audio.solo && scope.jobNumber)return (scope.jobRows&(1u<<row))!=0;
    return scope.motion[row].busy || scope.motion[row].energy>.08f;
}
-(void)drawUnit:(int)i{
    int model=slotModel[i];
    BOOL enabled=audible(i);
    CGFloat light=audio.playing && enabled?glow[i]:0;
    NSRect rect=cabinetFrame(model);
    CGFloat scale=cabinetScale;
    if(advanced){
        NSRect meter=channelDisplay(i);
        scale=.29;
        rect=R(NSMidX(meter)-200*scale,NSMinY(meter)+47-120*scale,400*scale,240*scale);
    }
    int activity=setting(control(i,rowActivity));
    Motion m=light?scope.motion[i]:(Motion){0};
    float angle=light?phase[i]:0;
    void (^paint)(CGContextRef)=^(CGContextRef c){
        CGContextTranslateCTM(c,NSMinX(rect),NSMinY(rect));
        CGContextScaleCTM(c,scale,scale);
        if(advanced)drawCutawayArt(c,model,m,angle,activity*.01f);
        else{
            CGContextTranslateCTM(c,0,cabinetSize[model].paper);
            float position=model==dotMatrix || model==cardReader?m.position:angle;
            drawCabinet(c,model,position,m.energy,m.contacts,light);
        }
    };
    if(light){
        CGContextRef c=NSGraphicsContext.currentContext.CGContext;
        CGContextSaveGState(c);
        paint(c);
        CGContextRestoreGState(c);
    }else{
        NSRect target=NSIntegralRect(rect);
        if(!unitsAtRest[i] || (advanced && cachedActivity[i]!=activity)){
            cachedActivity[i]=activity;
            unitsAtRest[i]=raster(target.size,^(CGContextRef c){
                CGContextTranslateCTM(c,-NSMinX(target),-NSMinY(target));
                paint(c);
            });
        }
        CGFloat opacity=advanced?(enabled?.85:.32):(enabled?1:.43);
        [unitsAtRest[i] drawInRect:target fromRect:NSZeroRect operation:NSCompositingOperationSourceOver
                          fraction:opacity respectFlipped:YES hints:nil];
    }
}
-(void)drawBus{
    CGFloat cpu=cabinetCenter(mainframe),start=shelfY+6;
    BOOL linked=audio.linked && !audio.solo;
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGFloat light[channels]={0},hub=0;
    line(cabinetCenter(cardReader),busY,cabinetCenter(dotMatrix),busY,phosphor.wire,1.5);
    for(int i=0;i<channels;i++){
        if(!audio.playing || !audible(i))continue;
        light[i]=glow[i];
        if(linked || slotModel[i]==mainframe)hub=MAX(hub,light[i]);
        if(linked && light[i] && slotModel[i]!=mainframe){
            CGContextSetAlpha(c,light[i]);
            line(cpu,busY,cabinetCenter(slotModel[i]),busY,phosphor.glow,2.2);
        }
    }
    CGContextSetAlpha(c,1);
    for(int i=0;i<channels;i++){
        CGFloat x=cabinetCenter(slotModel[i]);
        BOOL center=slotModel[i]==mainframe,enabled=audible(i);
        CGFloat intensity=center?hub:light[i];
        unsigned stem=cabinetTone(enabled?phosphor.wire:phosphor.mutedWire,phosphor.glow,intensity);
        unsigned edge=cabinetTone(enabled?phosphor.outline:phosphor.mutedOutline,phosphor.glow,intensity);
        unsigned fill=cabinetTone(phosphor.field,phosphor.glow,intensity);
        line(x,start,x,busY,stem,1.5+intensity*.6);
        if(center){
            CGContextSaveGState(c);
            CGContextTranslateCTM(c,x,busY);
            CGContextRotateCTM(c,M_PI_4);
            cabFrame(c,-5.5,-5.5,11,11,0,edge,1.75,fill);
            CGContextRestoreGState(c);
        }else cabCircle(c,x,busY,4.7,fill,edge,1.75);
    }
    CGContextRestoreGState(c);
}
-(void)drawJobHeader{
    BOOL on=audio.playing,hasWork=NO;
    int units=0,active[2],n=0;
    for(int k=0;k<count;k++){
        int model=jobOrder[k],i=slotForModel(model);
        if(!audible(i))continue;
        units++;
        if(!audio.strip[i].activity || !audio.strip[i].frequency || !audio.intensity)continue;
        hasWork=YES;
        if(n<2 && (scope.jobRows&(1u<<i)))active[n++]=model;
    }
    BOOL linked=audio.linked && !audio.solo;
    CGFloat y=NSMidY(jobLabel());
    NSString *mode=audio.solo?@"SOLO":linked?@"JOB":@"MIX";
    NSString *number=audio.solo?unitNumber(audio.solo-1):linked?
        (on && scope.jobNumber?[NSString stringWithFormat:@"%02d",scope.jobNumber]:@"–"):
        [NSString stringWithFormat:@"%02d",units];
    NSDictionary *style=displayStyle(16,phosphor.text);
    CGFloat w=[mode sizeWithAttributes:style].width;
    keyTitle(mode,P(68+w/2,y),style,0);
    displayBadge(number,P(68+w+30,y),16);
    NSString *status=failed?@"ERROR":!on?@"STANDBY":hasWork?@"RUNNING":@"IDLE";
    displayStatus(status,932,y,failed?phosphor.accent[3]:on && hasWork?phosphor.glow:phosphor.text);
    if(linked && on && scope.jobNumber && n){
        if(n==1)displayOperation(active[0],500,y,18);
        else{
            displayOperation(active[0],356,y,16);
            line(500,y-11,500,y+11,phosphor.wire,1.5);
            displayOperation(active[1],644,y,16);
        }
    }else{
        NSString *caption=!units?@"ALL UNITS OFF":audio.solo?titles[slotModel[audio.solo-1]].uppercaseString:
            !on?@"CLICK A CABINET TO INSPECT":!audio.intensity?@"INTENSITY 0%":
            !hasWork?@"UNITS AT REST":linked?@"WAIT":@"INDEPENDENT";
        keyTitle(caption,P(500,y),displayStyle(16,phosphor.text),0);
    }
}
-(void)drawJobPath:(NSRect)dirty{
    NSRect screen=displayGlass();
    if(!NSContainsRect(NSInsetRect(screen,8,8),dirty))displayBezel(screen,dark);
    box(screen,8,phosphor.field);
    if(NSIntersectsRect(jobLabel(),dirty))[self drawJobHeader];
    if(NSIntersectsRect(busBounds(),dirty))[self drawBus];
    for(int i=0;i<channels;i++)
        if(NSIntersectsRect(cabinetTarget(i),dirty))[self drawUnit:i];
}
-(void)drawCutaway:(NSRect)dirty row:(int)row{
    NSRect screen=cutawayGlass(),art=cutawayArtFrame();
    if(!NSContainsRect(NSInsetRect(screen,8,8),dirty))displayBezel(screen,dark);
    box(screen,8,phosphor.field);
    BOOL working=[self working:row];
    if(NSIntersectsRect(R(160,88,680,44),dirty))drawCutawayHeader(row,working,failed);
    if(NSIntersectsRect(art,dirty)){
        int index=control(row,rowActivity);
        Motion m=working && dragging!=index+1?scope.motion[row]:(Motion){0};
        CGContextRef c=NSGraphicsContext.currentContext.CGContext;
        CGContextSaveGState(c);
        CGContextTranslateCTM(c,NSMinX(art),NSMinY(art));
        drawCutawayArt(c,slotModel[row],m,phase[row],setting(index)*.01f);
        CGContextRestoreGState(c);
    }
    for(int field=0;field<rowControls;field++){
        int i=control(row,field),value=setting(i);
        CGFloat t=dialPosition(field,value);
        NSRect dial=cutawayDial(field);
        if(NSIntersectsRect(dial,dirty))drawDial(dial,field,t,dark,dragging==i+1);
        if(NSIntersectsRect(cutawayReadout(field),dirty))drawReadout(field,value,t);
    }
}
-(void)meters:(NSRect)dirty{
    for(int i=0;i<channels;i++){
        NSRect r=channelDisplay(i);
        if(!NSIntersectsRect(NSInsetRect(r,0,-1),dirty))continue;
        NSRect strip=meterStrip(i);
        CGFloat y=NSMidY(strip);
        BOOL live=audible(i),work=[self working:i];
        box(NSOffsetRect(r,0,1),6,dark?0x505654:0xfffaee);
        box(r,6,work?phosphor.glow:0x09090d);
        box(NSInsetRect(r,2,2),5,phosphor.field);
        if(NSMinY(dirty)<NSMinY(strip))[self drawUnit:i];
        label(unitNumber(i),NSMinX(strip)-23,y-8,12,live?phosphor.bright:phosphor.text,1,.3,0);
        int bars=audio.playing && live?litBars(levels[i]):0;
        for(int j=0;j<11;j++){
            box(R(NSMinX(strip)+8*j,NSMinY(strip),6,NSHeight(strip)),1,j<bars?(j>=10?phosphor.accent[3]:phosphor.glow):phosphor.meter);
        }
    }
}
-(void)mixer:(NSRect)dirty{
    [self meters:dirty];
    for(int i=0;i<channels;i++){
        CGFloat x=NSMinX(channelKey(i))-4;
        if(x>31){
            line(x,196,x,491,dark?0x171b1b:0xbab7ac,1);
            line(x+1,196,x+1,491,dark?0x414647:0xfaf6e9,1);
        }
        for(int j=0;j<rowControls;j++)fader(control(i,j),dark);
    }
}
-(void)unitKeys:(NSRect)dirty{
    int selected=[self cutawayRow];
    for(int i=0;i<channels;i++){
        NSRect key=channelKey(i);
        if(!NSIntersectsRect(NSInsetRect(key,0,-2),dirty))continue;
        BOOL enabled=audible(i);
        drawUnitKey(key,i,dark,enabled,[self working:i] || (audio.solo && enabled),selected==i);
    }
}
-(void)modeKeys:(unsigned)text{
    NSPoint mode=key(compactKey(),NO,NO,dark);
    CGFloat outer=11;
    for(int sign=-1;sign<=1;sign+=2){
        CGFloat x=mode.x+sign*(compact?outer:2),y=mode.y-sign*(compact?outer:2);
        CGFloat delta=sign*(compact?-1:1);
        line(x,y,x+delta*(outer-2),y-delta*(outer-2),text,2);
        line(x-delta,y,x+delta*outer*.67,y,text,2);
        line(x,y+delta,x,y-delta*outer*.67,text,2);
    }
    if(compact)return;
    if(audio.solo){
        NSPoint back=key(endSoloKey(),YES,NO,dark);
        indicator(back,0x69ff9f,dark);
        keyTitle(@"End solo",P(back.x,back.y+8),textStyle(14,text,0,-.25),0);
    }
    NSPoint mix=key(mixerKey(),advanced,NO,dark);
    NSString *caption=advanced?@"Done":@"Mixer";
    CGFloat iconX=mix.x,iconY=mix.y;
    if(!audio.solo)iconX=keyTitle(caption,mix,textStyle(18,text,0,0),42)+12;
    else{
        keyTitle(caption,P(mix.x,mix.y+9),textStyle(14,text,0,0),0);
        iconY-=11;
    }
    CGFloat pitch=10;
    for(int k=0;k<3;k++){
        CGFloat x=iconX+pitch*(k-1);
        line(x,iconY-9,x,iconY+9,text,1.6);
        box(R(x-pitch*.35,iconY-(k==1?-1:6),pitch*.7,5),1,0xe95722);
    }
}
-(void)drawHeader:(NSRect)dirty{
    NSRect lamp=[self activityLamp];
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,NSMinX(lamp),NSMinY(lamp));
    CGContextScaleCTM(c,NSWidth(lamp)/24,NSHeight(lamp)/24);
    if(NSIntersectsRect(dirty,lamp))drawActivityLamp(audio.playing && litKeys && !failed,dark);
    if(NSMaxX(dirty)>NSMaxX(lamp)){
        CGFloat vents=compact?211.5:222;
        NSString *name=@"MAINFRAME SOUNDS";
        NSDictionary *style=textStyle(15,dark?0xf1eee3:ink,1,1.2);
        [name drawAtPoint:P(vents-(compact?20:30)-[name sizeWithAttributes:style].width,3.5) withAttributes:style];
        for(int j=0;j<(compact?7:19);j++){
            box(R(vents+j*8.5,1.5,4.5,24),2,dark?0x565c5b:0xfffdf2);
            box(R(vents+j*8.5,0,4.5,24),2,dark?0x101213:0x373932);
        }
    }
    CGContextRestoreGState(c);
}
-(void)drawRect:(NSRect)dirty{
    dark=isDark(self);
    unsigned text=dark?0xf1eee3:ink;
    int inspected=[self cutawayRow];
    if(!compact && !advanced && NSContainsRect(inspected<0?displayGlass():cutawayGlass(),dirty)){
        if(inspected<0)[self drawJobPath:dirty];else [self drawCutaway:dirty row:inspected];
        return;
    }
    faceplate(self.bounds,dark);
    if(NSMinY(dirty)<60)[self drawHeader:dirty];
    if(NSMaxY(dirty)<60)return;
    if(advanced && NSContainsRect(R(29,67,942,122),dirty)){ [self meters:dirty]; return; }
    if(!compact && NSContainsRect(R(31,508,938,82),dirty)){ [self unitKeys:dirty]; return; }
    if(!compact){
        if(NSMinY(dirty)<508){
            if(advanced)[self mixer:dirty];
            else if(inspected>=0)[self drawCutaway:dirty row:inspected];
            else [self drawJobPath:dirty];
        }
        if(NSMaxY(dirty)<=508)return;
        [self unitKeys:dirty];
        if(NSMaxY(dirty)<602)return;
        line(31,603,969,603,dark?0x151818:0xaaa89d,1);
        line(31,604,969,604,dark?0x484c4d:0xfbf8eb,1);
    }
    [self modeKeys:text];
    for(int i=firstControl();i<globalControls;i++)fader(i,dark);
    BOOL on=audio.playing;
    NSPoint center=key(powerKey(),on,YES,dark);
    CGFloat size=compact?11:16;
    CGFloat x=keyTitle(on?@"STOP":@"START",center,textStyle(compact?15:21,ink,0,compact?.15:.6),compact?17:27);
    if(on) box(R(x,center.y-size/2,size,size),1,ink);
    else{
        NSBezierPath *play=[NSBezierPath bezierPath];
        [play moveToPoint:P(x,center.y-size*.625)]; [play lineToPoint:P(x+size,center.y)]; [play lineToPoint:P(x,center.y+size*.625)];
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
        memset(phase,0,sizeof phase);
        memset(levels,0,sizeof levels);
        memset(glow,0,sizeof glow);
        litKeys=0;
        memset(&scope,0,sizeof scope);
        self.needsDisplay=YES;
        return;
    }
    if(!audio.queue){
        if(--retryTicks<=0) [self connectAudio];
        return;
    }
    if(!audio.playing || !(self.window.occlusionState & NSWindowOcclusionStateVisible))return;
    [self refreshScope];
}
-(void)refreshScope{
    int number=scope.jobNumber,inspected=[self cutawayRow];
    unsigned rows=scope.jobRows;
    os_unfair_lock_lock(&audio.lock);
    scope=audio.scope;
    os_unfair_lock_unlock(&audio.lock);
    BOOL paired=__builtin_popcount(scope.jobRows)>1;
    unsigned lights=0;
    for(int i=0;i<channels;i++){
        BOOL working=[self working:i];
        if(working)lights|=1u<<i;
        if(compact)continue;
        float previous=levels[i];
        levels[i]=fmaxf(scope.peaks[i],previous*.82f);
        if((litKeys^lights)&(1u<<i)){
            [self setNeedsDisplayInRect:channelKey(i)];
            if(i==inspected)[self setNeedsDisplayInRect:R(670,88,164,44)];
        }
        if(!working && glow[i]==0){
            if(advanced && litBars(previous)!=litBars(levels[i]))[self setNeedsDisplayInRect:meterStrip(i)];
            continue;
        }
        float lastGlow=glow[i];
        glow[i]+=(working-glow[i])*(working?.56f:.32f);
        if(glow[i]<.02f || (paired && !working))glow[i]=0;
        if(glow[i]>.99f)glow[i]=1;
        Motion m=scope.motion[i];
        phase[i]=fmodf(phase[i]+.32f*(m.model==tapeUnit?m.energy:m.speed),2*M_PI);
        if(advanced)[self setNeedsDisplayInRect:channelDisplay(i)];
        else if(inspected>=0){
            if(i==inspected)[self setNeedsDisplayInRect:cutawayArtFrame()];
        }else{
            int model=slotModel[i];
            [self setNeedsDisplayInRect:unitBounds(model)];
            if(model!=mainframe && glow[i]!=lastGlow && audio.linked && !audio.solo)
                [self setNeedsDisplayInRect:linkBounds(model)];
        }
    }
    if((litKeys!=0)!=(lights!=0))[self setNeedsDisplayInRect:[self activityLamp]];
    litKeys=lights;
    if(!compact && !advanced && inspected<0 && (number!=scope.jobNumber || rows!=scope.jobRows))
        [self setNeedsDisplayInRect:jobLabel()];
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
    if(!audio.playing){
        litKeys=0;
        scope.jobRows=scope.jobNumber=0;
#ifdef MAINFRAME_UPDATES
        [updates playbackStopped];
#endif
    }
    [self sound:2];
}
-(void)updateLampTip{
    if(lampTip)[self removeToolTip:lampTip];
    lampTip=[self addToolTipRect:[self activityLamp] owner:@"Lights up while a component is working." userData:NULL];
}
-(void)resetCursorRects{
    [super resetCursorRects];
    if(advanced || compact)return;
    if([self cutawayRow]<0){
        for(int i=0;i<channels;i++)[self addCursorRect:cabinetTarget(i) cursor:NSCursor.pointingHandCursor];
    }else{
        [self addCursorRect:cutawayBack() cursor:NSCursor.pointingHandCursor];
        for(int field=0;field<rowControls;field++){
            [self addCursorRect:cutawayDial(field) cursor:NSCursor.openHandCursor];
            [self addCursorRect:cutawayReadout(field) cursor:NSCursor.resizeUpDownCursor];
        }
    }
}
-(void)updateHelp{
    [self removeAllToolTips];
    [self.window invalidateCursorRectsForView:self];
    lampTip=0;
    [self updateLampTip];
    [self addToolTipRect:compactKey() owner:compact?@"Show the mainframe display (⇧⌘M).":@"Switch to compact mode (⇧⌘M)." userData:NULL];
    if(compact)return;
    int inspected=[self cutawayRow];
    if(audio.solo)[self addToolTipRect:endSoloKey() owner:inspected<0?@"Restore the full mix (Esc).":@"Restore the full mix." userData:NULL];
    [self addToolTipRect:mixerKey() owner:advanced?(returnToCompact?@"Return to compact mode (M).":@"Return to the mainframe display (M)."):@"Adjust frequency, activity, volume and stereo position for each unit (M)." userData:NULL];
    [self addToolTipRect:NSInsetRect(track(intensityControl),-15,-21) owner:@"Raise intensity for longer bursts and shorter pauses. Above 50%, two linked units can work at once." userData:NULL];
    [self addToolTipRect:NSInsetRect(track(fanControl),-15,-21) owner:@"Adjust the soft, rain-like airflow. Set Fan to zero for quiet gaps between jobs." userData:NULL];
    if(inspected>=0){
        [self addToolTipRect:cutawayBack() owner:@"Return to the job path (Esc)." userData:NULL];
        NSString *tips[]={@"Drag to change how often this unit works. Hold Shift for fine adjustment.",
                          @"Drag to change how busy this unit gets. Hold Shift for fine adjustment.",
                          @"Drag to change this unit’s volume. Hold Shift for fine adjustment.",
                          @"Drag to move this unit left or right. Double-click to center it."};
        for(int field=0;field<rowControls;field++){
            NSString *hint=field==rowPan?@"Turn or scroll to pan. Double-click to center.":
                @"Click a tick, turn the knob or scroll. Hold Shift for fine adjustment.";
            [self addToolTipRect:cutawayDial(field) owner:hint userData:NULL];
            [self addToolTipRect:cutawayReadout(field) owner:tips[field] userData:NULL];
        }
    }
    for(int i=0;i<channels;i++){
        unitHints[i]=[NSString stringWithFormat:@"%@. %@",titles[slotModel[i]],audio.solo?@"Click the lit unit to end solo.":@"Click to switch on or off. Option-click to solo."];
        [self addToolTipRect:channelKey(i) owner:unitHints[i] userData:NULL];
        if(advanced){
            [self addToolTipRect:NSInsetRect(track(control(i,rowFrequency)),-15,-18) owner:@"How often this unit works. At 10% it joins about one in ten linked jobs. Zero keeps it idle." userData:NULL];
            [self addToolTipRect:NSInsetRect(track(control(i,rowActivity)),-15,-18) owner:@"How busy this unit gets when it works. Zero keeps it idle." userData:NULL];
            [self addToolTipRect:NSInsetRect(track(control(i,rowPan)),-15,-18) owner:@"Drag to position this unit. Double-click to center it." userData:NULL];
        }else if(inspected<0){
            cabinetHints[i]=[NSString stringWithFormat:@"Inspect %@ and adjust its sound.",titles[slotModel[i]]];
            [self addToolTipRect:cabinetTarget(i) owner:cabinetHints[i] userData:NULL];
        }
    }
}
-(void)viewDidMoveToWindow{
    [super viewDidMoveToWindow];
    if(self.window)[self updateHelp];
}
-(void)solo:(int)row{
    audio.solo=audio.solo==row+1?0:row+1;
    scope.jobNumber=scope.jobRows=0;
    [self updateHelp];
    [self sound:2];
}
-(void)switchUnit:(int)row{
    audio.strip[row].enabled=!audio.strip[row].enabled;
    storeMix();
    [self sound:2];
}
-(void)toggleJobs:(id)sender{
    audio.linked=!audio.linked;
    scope.jobRows=scope.jobNumber=0;
    [NSUserDefaults.standardUserDefaults setBool:audio.linked forKey:@"LinkedJobs"];
    [self sound:2];
}
-(BOOL)validateMenuItem:(NSMenuItem*)item{
    if(item.action==@selector(toggleCompact:)){
        item.state=compact;
        return YES;
    }
    if(item.action==@selector(toggleMixer:)){
        item.state=advanced;
        return YES;
    }
    if(item.action==@selector(toggleJobs:)){
        item.state=audio.linked;
        return !audio.solo;
    }
    return YES;
}
-(void)rememberFrame{
    if(compact)compactFrame=self.window.frame;
    else regularFrame=self.window.frame;
}
-(void)resizeForMode{
    NSWindow *window=self.window;
    NSRect visible=(window.screen ?: NSScreen.mainScreen).visibleFrame;
    NSRect frame=compact?compactFrame:regularFrame;
    if(NSIsEmptyRect(frame) || NSWidth(frame)>NSWidth(visible) || NSHeight(frame)>NSHeight(visible)){
        frame.size=panelSize(visible.size);
        frame.origin=P(NSMinX(window.frame),NSMaxY(window.frame)-NSHeight(frame));
    }
    frame.origin.x=MAX(NSMinX(visible),MIN(NSMaxX(visible)-NSWidth(frame),NSMinX(frame)));
    frame.origin.y=MAX(NSMinY(visible),MIN(NSMaxY(visible)-NSHeight(frame),NSMinY(frame)));
    configureWindow(window);
    [window setFrame:frame display:NO];
    self.superview.needsLayout=YES;
    [self.superview layoutSubtreeIfNeeded];
}
-(void)clearDisplayCache{
    for(int i=0;i<channels;i++)unitsAtRest[i]=nil;
}
-(void)setCompactLayout:(BOOL)next{
    if(compact==next)return;
    BOOL full=(self.window.styleMask&NSWindowStyleMaskFullScreen)!=0;
    if(self.window && !full)[self rememberFrame];
    compact=next;
    memset(glow,0,sizeof glow);
    if(compact){
        [self clearDisplayCache];
        memset(levels,0,sizeof levels);
    }else if(audio.playing)[self refreshScope];
    if(!self.window){
        self.frame=panelBounds();
        self.bounds=panelBounds();
    }else if(full){
        self.superview.needsLayout=YES;
        [self.superview layoutSubtreeIfNeeded];
    }else [self resizeForMode];
}
-(void)toggleCompact:(id)sender{
    [self finishDrag];
    advanced=returnToCompact=NO;
    [self setCompactLayout:!compact];
    [NSUserDefaults.standardUserDefaults setBool:compact forKey:@"CompactMode"];
    [self updateHelp];
    [self sound:1];
}
-(void)toggleMixer:(id)sender{
    [self finishDrag];
    advanced=!advanced;
    [self clearDisplayCache];
    if(advanced)returnToCompact=compact;
    [self setCompactLayout:!advanced && returnToCompact];
    [self updateHelp];
    [self sound:1];
}
-(void)showCutaway:(int)row{
    [self finishDrag];
    selectedUnit=row+1;
    [self updateHelp];
    [self sound:1];
}
-(void)positionChannels:(NSMenuItem*)item{
    const int positions[channels]={0,-55,55,26,-26,-74,74};
    for(int i=0;i<channels;i++)audio.strip[i].pan=item.tag?positions[i]:0;
    storeMix();
    [self sound:1];
}
-(void)redrawDial:(int)i{
    int field=(i-globalControls)%rowControls;
    [self setNeedsDisplayInRect:NSUnionRect(cutawayDial(field),cutawayReadout(field))];
    if(field==rowActivity)[self setNeedsDisplayInRect:cutawayArtFrame()];
}
-(void)scrollWheel:(NSEvent*)e{
    int row=[self cutawayRow];
    if(row<0 || dragging || e.momentumPhase!=NSEventPhaseNone)return;
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    int field=cutawayFieldAt(p);
    if(field<0)return;
    int i=control(row,field),old=setting(i);
    if(scrollControl!=i || e.phase==NSEventPhaseBegan || !e.hasPreciseScrollingDeltas)scrollRemainder=0;
    scrollControl=i;
    CGFloat delta=e.scrollingDeltaY;
    if(e.isDirectionInvertedFromDevice)delta=-delta;
    if(e.hasPreciseScrollingDeltas)delta*=(e.modifierFlags & NSEventModifierFlagShift)?.05:.2;
    scrollRemainder+=delta;
    int steps=trunc(scrollRemainder);
    if(!steps)return;
    scrollRemainder-=steps;
    adjust(i,old+steps);
    if(setting(i)==old)return;
    if(old/10!=setting(i)/10)[self sound:3];else [self redrawDial:i];
    storeMix();
}
-(void)mouseDragged:(NSEvent*)e{
    if(!dragging)return;
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    int i=dragging-1,old=setting(i);
    if(i>=globalControls && [self cutawayRow]>=0){
        int field=(i-globalControls)%rowControls;
        moveDial(&dialDrag,field,p,(e.modifierFlags & NSEventModifierFlagShift)!=0);
        adjust(i,dialSetting(field,dialDrag));
    }else{
        NSRect r=track(i);
        float fraction=(p.x-grabOffset-NSMinX(r))/r.size.width;
        int value=isPan(i)?lround(fraction*200)-100:lround(fraction*100);
        adjust(i,isPan(i) && abs(value)<4?0:value);
    }
    if(old==setting(i))return;
    if(old/10!=setting(i)/10)[self sound:3];
    else if(i>=globalControls && [self cutawayRow]>=0)[self redrawDial:i];
    else self.needsDisplay=YES;
}
-(void)finishDrag{
    if(dragging>globalControls){
        storeMix();
        if([self cutawayRow]>=0)[self redrawDial:dragging-1];
    }
    if(dragging==intensityControl+1)[NSUserDefaults.standardUserDefaults setInteger:setting(intensityControl) forKey:@"Intensity"];
    if(dragging==fanControl+1)[NSUserDefaults.standardUserDefaults setInteger:setting(fanControl) forKey:@"Fan"];
    dragging=0;
}
-(void)mouseUp:(NSEvent*)e{[self finishDrag];}
-(void)mouseDown:(NSEvent*)e{
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    int previousDial=lastDial;
    lastDial=-1;
    if(p.y<(compact?NSMinY(compactKey()):68)){ [self.window performWindowDragWithEvent:e]; return; }
    if(NSPointInRect(p,powerKey())){ [self toggle]; return; }
    if(NSPointInRect(p,compactKey())){ [self toggleCompact:nil]; return; }
    if(!compact){
        if(NSPointInRect(p,mixerKey())){ [self toggleMixer:nil]; return; }
        if(audio.solo && NSPointInRect(p,endSoloKey())){ [self solo:-1]; return; }
        for(int i=0;i<channels;i++){
            if(NSPointInRect(p,channelKey(i))){
                if(audio.solo || (e.modifierFlags & NSEventModifierFlagOption))[self solo:i];
                else [self switchUnit:i];
                return;
            }
        }
        if(!advanced){
            int row=[self cutawayRow];
            if(row<0){
                for(int i=0;i<channels;i++)if(NSPointInRect(p,cabinetTarget(i))){
                    [self showCutaway:i];
                    return;
                }
            }else{
                if(NSPointInRect(p,cutawayBack())){ [self showCutaway:-1]; return; }
                int field=cutawayFieldAt(p);
                if(field>=0){
                    int i=control(row,field);
                    if(e.clickCount>1 && previousDial!=i)return;
                    lastDial=i;
                    if(isPan(i) && e.clickCount==2){
                        adjust(i,0);
                        [self sound:3];
                        storeMix();
                        return;
                    }
                    dragging=i+1;
                    int old=setting(i);
                    dialDrag=beginDial(field,old,p,(e.modifierFlags & NSEventModifierFlagShift)!=0);
                    adjust(i,dialSetting(field,dialDrag));
                    if(setting(i)!=old)[self sound:3];else [self redrawDial:i];
                    return;
                }
            }
        }
    }
    for(int i=firstControl();i<(advanced?control(channels,0):globalControls);i++){
        NSRect r=track(i);
        if(NSPointInRect(p,NSInsetRect(r,-16,-21))){
            if(isPan(i) && e.clickCount==2){
                adjust(i,0);
                [self sound:3];
                storeMix();
                return;
            }
            CGFloat offset=p.x-thumb(i,r);
            grabOffset=fabs(offset)<=(i<globalControls?13:10)?offset:0;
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
    else if(k>='1' && k<'1'+channels){if(!e.isARepeat)[self solo:k-'1'];}
    else if(k=='m'){if(!e.isARepeat)[self toggleMixer:nil];}
    else if(k=='c'){if(!e.isARepeat)[self toggleCompact:nil];}
    else if(k=='l' && !audio.solo){if(!e.isARepeat)[self toggleJobs:nil];}
    else if(k==27 && [self cutawayRow]>=0)[self showCutaway:-1];
    else if(k==27 && audio.solo)[self solo:-1];
    else if(k==27 && advanced)[self toggleMixer:nil];
    else if(k==NSLeftArrowFunctionKey||k==NSRightArrowFunctionKey){
        if(audio.solo){
            int i=control(audio.solo-1,rowActivity);
            adjust(i,setting(i)+(k==NSLeftArrowFunctionKey?-5:5));
            storeMix();
            [self sound:3];
        }
    }else if(k==NSDownArrowFunctionKey||k==NSUpArrowFunctionKey){
        adjust(masterControl,setting(masterControl)+(k==NSDownArrowFunctionKey?-5:5));
        [self sound:3];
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
    NSSize panel=panelBounds().size;
    CGFloat scale=MIN((size.width-2*x)/panel.width,(size.height-2*y)/panel.height);
    return R((size.width-panel.width*scale)/2,(size.height-panel.height*scale)/2,panel.width*scale,panel.height*scale);
}
static void rackHandle(CGFloat x,BOOL dark){
    for(int j=0;j<2;j++){
        CGFloat y=j?panelHeight-33:33;
        box(R(x-7,y-6,14,14),7,dark?0x494f50:0xfffcf0);
        box(R(x-7,y-7,14,14),7,dark?0x151819:0x77786f);
        gradient(R(x-5.5,y-5.5,11,11),5.5,dark?0x656b6d:0xd4d1c6,dark?0x383c3d:0x989990);
        line(x-2.5,y+2.5,x+2.5,y-2.5,dark?0x181b1b:0x5c5c56,1.6);
    }
    box(R(x-16,122,32,479),9,dark?0x545959:0xfffbee);
    box(R(x-16,120,32,479),9,dark?0x0d1010:0x656660);
    gradient(R(x-14,122,28,474),7,0x151819,0x373a39);
    box(R(x-10,129,20,461),6,0x090b0c);
    gradient(R(x-10,126,20,459),6,0x585c5c,0x252728);
    box(R(x-9,129,18,451),5,0x343839);
    line(x-7,137,x-7,572,0x46494a,1);
}
@interface Cabinet : NSView <NSWindowDelegate>
@end
@implementation Cabinet
-(BOOL)isFlipped{return YES;}
-(BOOL)isOpaque{return YES;}
-(void)windowWillEnterFullScreen:(NSNotification*)note{
    [(Panel *)self.subviews.firstObject rememberFrame];
}
-(void)windowDidExitFullScreen:(NSNotification*)note{
    [(Panel *)self.subviews.firstObject resizeForMode];
}
-(NSApplicationPresentationOptions)window:(NSWindow*)window willUseFullScreenPresentationOptions:(NSApplicationPresentationOptions)options{
    return options|NSApplicationPresentationAutoHideToolbar;
}
-(void)layout{
    [super layout];
    Panel *panel=(Panel *)self.subviews.firstObject;
    BOOL full=(self.window.styleMask&NSWindowStyleMaskFullScreen)!=0;
    panel.frame=fittedPanel(self.bounds.size,full,self.safeAreaInsets);
    panel.bounds=panelBounds();
    [panel updateLampTip];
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
    if(compact)return;
    CGFloat scale=NSWidth(frame)/panelWidth;
    if(scale<=0 || NSMinX(frame)<55*scale)return;
    [NSGraphicsContext saveGraphicsState];
    CGContextRef context=NSGraphicsContext.currentContext.CGContext;
    CGContextTranslateCTM(context,NSMinX(frame),NSMinY(frame));
    CGContextScaleCTM(context,scale,scale);
    CGFloat inset=MIN(60,NSMinX(frame)*.5/scale);
    rackHandle(-inset,dark);
    rackHandle(panelWidth+inset,dark);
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
        NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
        restoreMix([prefs arrayForKey:@"MixerRows"],[prefs objectForKey:@"LinkedJobs"]);
        compact=[prefs boolForKey:@"CompactMode"];
        restoreRoom(prefs);
        NSApplication *app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSRect bounds=NSZeroRect;
        bounds.size=panelSize(NSScreen.mainScreen.visibleFrame.size);
        Panel *panel=[[Panel alloc] initWithFrame:bounds];
        app.delegate=panel;
        NSWindow *window=[[NSWindow alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskResizable|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskFullSizeContentView backing:NSBackingStoreBuffered defer:NO];
        window.title=@"Mainframe Sounds";
        window.titleVisibility=NSWindowTitleHidden;
        window.titlebarAppearsTransparent=YES;
        window.releasedWhenClosed=NO;
        configureWindow(window);
        window.toolbar=[[NSToolbar alloc] initWithIdentifier:@"WindowControls"];
        window.toolbarStyle=NSWindowToolbarStyleUnified;
        window.titlebarSeparatorStyle=NSTitlebarSeparatorStyleNone;
        Cabinet *cabinet=[[Cabinet alloc] initWithFrame:bounds];
        window.contentView=cabinet;
        window.delegate=cabinet;
        [window.contentView addSubview:panel];
        panel.bounds=panelBounds();
        [window makeFirstResponder:panel];
        [window center];
        NSMenu *menu=[NSMenu new];
        NSMenu *mainMenu=[NSMenu new];
        [mainMenu addItemWithTitle:@"" action:nil keyEquivalent:@""].submenu=menu;
        NSMenu *appearance=[ThemeMenu new];
        [mainMenu addItemWithTitle:@"Appearance" action:nil keyEquivalent:@""].submenu=appearance;
        [appearance addItem:NSMenuItem.separatorItem];
        NSMenuItem *mode=[appearance addItemWithTitle:@"Compact Mode" action:@selector(toggleCompact:) keyEquivalent:@"M"];
        mode.target=panel;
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
        [menu addItemWithTitle:@"Quit Mainframe Sounds" action:@selector(terminate:) keyEquivalent:@"q"];
        app.mainMenu=mainMenu;
        [window makeKeyAndOrderFront:nil];
        [app activateIgnoringOtherApps:YES];
        [app run];
    }
    return 0;
}
