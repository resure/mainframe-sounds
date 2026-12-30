#import <Cocoa/Cocoa.h>

@interface PanelDefaults : NSObject
@end
@implementation PanelDefaults {
    NSMutableDictionary *values;
}
+(instancetype)standardUserDefaults{
    static PanelDefaults *defaults;
    if(!defaults){
        defaults=[self new];
        defaults->values=[NSMutableDictionary dictionary];
    }
    return defaults;
}
-(void)setObject:(id)value forKey:(NSString*)key{values[key]=value;}
-(void)setBool:(BOOL)value forKey:(NSString*)key{values[key]=@(value);}
-(void)setInteger:(NSInteger)value forKey:(NSString*)key{values[key]=@(value);}
-(id)objectForKey:(NSString*)key{return values[key];}
-(NSArray*)arrayForKey:(NSString*)key{return values[key];}
-(BOOL)boolForKey:(NSString*)key{return [values[key] boolValue];}
-(NSInteger)integerForKey:(NSString*)key{return [values[key] integerValue];}
@end

#define NSUserDefaults PanelDefaults
#define main panelMain
#include "main.m"
#undef main
#undef NSUserDefaults

@interface SilentPanel : Panel
@property unsigned dirtyKeys;
@property unsigned invalidations;
@property unsigned lampInvalidations;
@property unsigned headerInvalidations;
@property NSRect dirtyBus;
@property BOOL dirtyArt;
@end
@implementation SilentPanel
-(void)sound:(int)kind{self.needsDisplay=YES;}
-(void)setNeedsDisplayInRect:(NSRect)rect{
    self.invalidations++;
    if(NSIntersectsRect(rect,busBounds()))self.dirtyBus=NSUnionRect(self.dirtyBus,NSIntersectionRect(rect,busBounds()));
    if(NSIntersectsRect(rect,cutawayArtFrame()))self.dirtyArt=YES;
    if(NSEqualRects(rect,[self activityLamp]))self.lampInvalidations++;
    if(NSIntersectsRect(rect,jobLabel()))self.headerInvalidations++;
    for(int i=0;i<channels;i++){
        if(NSPointInRect(unitKeyLamp(channelKey(i)),rect))self.dirtyKeys|=1u<<i;
    }
    [super setNeedsDisplayInRect:rect];
}
@end

static NSBitmapImageRep *capture(Panel *panel,NSRect rect){
    NSBitmapImageRep *image=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
        pixelsWide:rect.size.width pixelsHigh:rect.size.height bitsPerSample:8 samplesPerPixel:4
        hasAlpha:YES isPlanar:NO colorSpaceName:NSCalibratedRGBColorSpace bytesPerRow:0 bitsPerPixel:32];
    assert(image.pixelsWide==rect.size.width && image.pixelsHigh==rect.size.height && image.samplesPerPixel==4);
    [panel cacheDisplayInRect:rect toBitmapImageRep:image];
    return image;
}

static void checkRedraw(Panel *panel,NSBitmapImageRep *full,NSRect dirty){
    NSBitmapImageRep *part=capture(panel,dirty);
    NSInteger doubleRoundings=0,limit=part.pixelsWide*part.pixelsHigh/(128*128);
    for(int y=0;y<part.pixelsHigh;y++)for(int x=0;x<part.pixelsWide;x++){
        NSUInteger expected[4],actual[4];
        [full getPixel:expected atX:x+dirty.origin.x y:y+dirty.origin.y];
        [part getPixel:actual atX:x y:y];
        for(int i=0;i<4;i++){
            int delta=abs((int)expected[i]-(int)actual[i]);
            if(!delta || (i<3 && delta==1))continue;
            if(i<3 && delta==2 && ++doubleRoundings<=limit)continue;
            fprintf(stderr,"Redraw mismatch at (%.0f,%.0f) in %s, linked=%d, region %s, channel %d, %lu vs %lu\n",
                    x+dirty.origin.x,y+dirty.origin.y,panel.appearance.name.UTF8String,audio.linked,
                    NSStringFromRect(dirty).UTF8String,i,expected[i],actual[i]);
            exit(1);
        }
    }
}

static void checkLayout(NSSize size,BOOL full,NSEdgeInsets safe){
    NSRect frame=fittedPanel(size,full,safe);
    assert(NSWidth(frame)>0 && fabs(NSWidth(frame)*NSHeight(panelBounds())-NSHeight(frame)*NSWidth(panelBounds()))<.01);
    assert(fabs(NSMidX(frame)-size.width/2)<.01 && fabs(NSMidY(frame)-size.height/2)<.01);
    if(full){
        assert(NSMinX(frame)+.01>=safe.left && NSMinY(frame)+.01>=safe.top);
        assert(NSMaxX(frame)<=size.width-safe.right+.01 && NSMaxY(frame)<=size.height-safe.bottom+.01);
    }else{
        assert(NSEqualRects(frame,R(0,0,size.width,size.height)));
        CGFloat scales[]={.78,1,1.4,1.8,2.8};
        for(int i=0;i<5;i++){
            CGFloat scale=scales[i];
            NSRect lamp=lampFrame(26/scale);
            assert(fabs(NSMidY(lamp)*scale-26)<.01);
            assert(NSMinY(lamp)>0 && NSMaxY(lamp)<60);
            assert(NSMinX(lamp)*scale>79);
        }
    }
}

static void checkKeys(Panel *panel,NSBitmapImageRep *image,unsigned working){
    BOOL dark=isDark(panel);
    int first=0;
    for(int i=0;i<channels;i++){
        NSRect key=channelKey(i);
        NSPoint lamp=unitKeyLamp(key);
        NSUInteger pixel[4];
        [image getPixel:pixel atX:lamp.x y:lamp.y];
        if(working&(1u<<i))assert(pixel[1]>200 && pixel[0]<160);
        else if(audible(i))assert(pixel[0]>200 && pixel[1]<160);
        else assert(pixel[0]<100 && pixel[1]<100);
        [image getPixel:pixel atX:NSMidX(key) y:NSMinY(key)+10];
        assert((pixel[1]>180 && pixel[1]>pixel[0]+60)==([panel cutawayRow]==i));
        int limit=NSMaxY(key)-9,top=limit;
        for(int y=NSMaxY(key)-27;y<top;y++)for(int x=NSMinX(key)+8;x<NSMaxX(key)-8;x++){
            [image getPixel:pixel atX:x y:y];
            if(dark?pixel[0]>175:pixel[0]<120)top=y;
        }
        if(!i)first=top;
        assert(top<limit && abs(top-first)<=1);
    }
}

static void checkMixSettings(void){
    restoreMix(nil,nil);
    assert(audio.linked && !audio.solo && !audio.playing && setting(intensityControl)==50);
    const int models[]={mainframe,winchester,scsiDrive,dotMatrix,tapeUnit,cardReader,relayComputer};
    int frequency[channels];
    for(int i=0;i<channels;i++){
        assert(slotModel[i]==models[i] && slotForModel(models[i])==i);
        frequency[i]=audio.strip[i].frequency;
    }
    int disk=slotForModel(winchester),scsi=slotForModel(scsiDrive),printer=slotForModel(dotMatrix);
    int reader=slotForModel(cardReader),relays=slotForModel(relayComputer);
    NSArray *legacy=@[@[@0,@99,@33,@NO,@82],@[@2,@65,@94,@YES,@0],
        @[@0,@42,@62,@YES,@-55],@[@4,@10,@56,@YES],@[@3,@38,@65,@NO,@-26]];
    restoreMix(legacy,@NO);
    assert(!audio.linked && !audio.strip[reader].enabled && !audio.strip[relays].enabled);
    restoreMix(legacy,@YES);
    assert(audio.linked && audio.strip[reader].enabled && audio.strip[relays].enabled);
    assert(audio.strip[disk].enabled && audio.strip[disk].pan==-55 && audio.strip[disk].volume==62);
    assert(!audio.strip[scsi].enabled && !audio.strip[printer].pan);
    NSArray *duplicate=@[@[@0,@5,@10,@YES,@54],@[@0,@20,@70,@YES,@25],
        @[@2,@0,@90,@NO],@[@3,@41,@60,@NO],@[@4,@80,@100,@NO]];
    restoreMix(duplicate,@YES);
    assert(audio.strip[disk].activity==5 && audio.strip[disk].pan==54);
    assert(!audio.strip[reader].enabled && !audio.strip[relays].enabled);
    for(int i=0;i<channels;i++)assert(audio.strip[i].frequency==frequency[i]);
    NSArray *saved=@[@[@6,@89,@24,@YES,@63,@41],@[@5,@3,@100,@NO,@-100,@0],@[@4,@10,@56,@YES,@26,@110],
        @[@3,@38,@65,@NO,@-26],@[@2,@65,@94,@YES,@0],@[@1,@26,@48,@YES,@55],@[@0,@42,@62,@YES,@-55]];
    restoreMix(saved,@YES);
    assert(!audio.strip[reader].enabled && audio.strip[reader].activity==3 && audio.strip[reader].pan==-100);
    assert(audio.strip[relays].enabled && audio.strip[relays].volume==24 && audio.strip[relays].pan==63);
    assert(audio.strip[scsi].enabled && audio.strip[scsi].activity==26);
    assert(audio.strip[relays].frequency==41 && !audio.strip[reader].frequency && audio.strip[printer].frequency==100);
    storeMix();
    NSArray *rows=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
    assert(rows.count==channels);
    for(int i=0;i<channels;i++){
        assert([rows[i] count]==6 && [rows[i][0] intValue]==slotModel[i]);
        assert([rows[i][5] intValue]==audio.strip[i].frequency);
    }
}

static void press(Panel *panel,unichar key){
    NSString *chars=[NSString stringWithCharacters:&key length:1];
    [panel keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0
        timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars
        isARepeat:NO keyCode:0]];
}

static NSEvent *pointer(Panel *panel,NSPoint point,NSEventModifierFlags flags,int clicks){
    return [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown location:[panel convertPoint:point toView:nil]
        modifierFlags:flags timestamp:0 windowNumber:0 context:nil eventNumber:0 clickCount:clicks pressure:1];
}

static void click(Panel *panel,NSRect rect,NSEventModifierFlags flags){
    assert(NSContainsRect(panel.bounds,rect));
    NSEvent *event=pointer(panel,P(NSMidX(rect),NSMidY(rect)),flags,1);
    [panel mouseDown:event];
    [panel mouseUp:event];
}

static void checkFaders(Panel *panel,int limit){
    assert(globalControls==3 && rowControls==4);
    for(int n=compact?masterControl:0;n<limit;n++){
        NSRect r=track(n);
        int before=setting(n);
        assert(NSContainsRect(panel.bounds,NSInsetRect(r,-1,-1)));
        if(n>=globalControls){
            int i=(n-globalControls)/rowControls;
            NSRect key=channelKey(i);
            assert(NSMidX(channelDisplay(i))==NSMidX(key));
            assert(NSMinX(r)-16>=NSMinX(key) && NSMaxX(r)+16<=NSMaxX(key));
        }
        [panel mouseDown:pointer(panel,P(thumb(n,r),NSMinY(r)),0,1)];
        for(int step=0;step<=2;step++){
            NSPoint p=P(NSMinX(r)+step*NSWidth(r)/2,NSMinY(r));
            [panel mouseDragged:pointer(panel,p,0,1)];
            assert(thumb(n,r)==p.x && setting(n)==(isPan(n)?100*(step-1):50*step));
        }
        [panel mouseUp:pointer(panel,P(NSMaxX(r),NSMinY(r)),0,1)];
        if(n==intensityControl)assert([PanelDefaults.standardUserDefaults integerForKey:@"Intensity"]==100);
        if(n==fanControl)assert([PanelDefaults.standardUserDefaults integerForKey:@"Fan"]==100);
        if(n>=globalControls && (n-globalControls)%rowControls==rowFrequency){
            int i=(n-globalControls)/rowControls;
            NSArray *rows=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
            assert([rows[i][5] intValue]==100);
        }
        if(isPan(n)){
            [panel mouseDown:pointer(panel,P(NSMaxX(r),NSMinY(r)),0,2)];
            assert(!setting(n));
        }
        adjust(n,before);
    }
}

static void checkSwitches(Panel *panel){
    int inspected=[panel cutawayRow];
    for(int i=0;i<channels;i++){
        BOOL wasEnabled=audio.strip[i].enabled;
        click(panel,channelKey(i),0);
        assert(audio.strip[i].enabled!=wasEnabled && !audio.solo && [panel cutawayRow]==inspected);
        click(panel,channelKey(i),0);
        assert(audio.strip[i].enabled==wasEnabled && !audio.solo && [panel cutawayRow]==inspected);
    }
}

static void checkInput(Panel *panel){
    int reader=slotForModel(cardReader);
    int fan=setting(fanControl);
    restoreRoom(PanelDefaults.standardUserDefaults);
    assert(setting(fanControl)==fan);
    NSRect f=track(fanControl);
    click(panel,R(NSMinX(f)-1,NSMinY(f)-1,2,2),0);
    assert([PanelDefaults.standardUserDefaults objectForKey:@"Fan"] && setting(fanControl)==0);
    adjust(fanControl,fan);
    restoreRoom(PanelDefaults.standardUserDefaults);
    assert(setting(fanControl)==0);
    adjust(fanControl,fan);
    press(panel,' ');
    assert(audio.playing);
    press(panel,' ');
    assert(!audio.playing);
    checkSwitches(panel);
    for(int i=0;i<channels;i++){
        press(panel,'1'+i);
        assert(audio.solo==i+1 && audio.linked);
        for(int j=0;j<channels;j++)assert(audible(j)==(i==j));
    }
    press(panel,27);
    assert(!audio.solo);
    click(panel,channelKey(reader),NSEventModifierFlagOption);
    assert(audible(reader) && !audio.strip[reader].enabled);
    int activity=audio.strip[reader].activity;
    press(panel,NSRightArrowFunctionKey);
    assert(audio.strip[reader].activity==activity+5 && !audio.strip[reader].frequency);
    press(panel,NSLeftArrowFunctionKey);
    assert(audio.strip[reader].activity==activity);
    press(panel,'m');
    assert(audio.solo==reader+1 && audio.linked);
    click(panel,endSoloKey(),0);
    assert(!audio.solo && !audible(reader));
    click(panel,channelKey(reader),0);
    assert(audible(reader));
    NSArray *before=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
    for(int i=0;i<channels;i++)click(panel,channelDisplay(i),0);
    assert([before isEqual:[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"]]);
    assert(audible(reader) && !audio.solo);
    checkFaders(panel,control(channels,0));
    NSMenuItem *item=[NSMenuItem new];
    [panel positionChannels:item];
    for(int i=0;i<channels;i++)assert(!audio.strip[i].pan);
    item.tag=1;
    [panel positionChannels:item];
    assert(!audio.strip[slotForModel(mainframe)].pan);
    assert(audio.strip[slotForModel(winchester)].pan<0 && audio.strip[slotForModel(scsiDrive)].pan>0);
    click(panel,mixerKey(),0);
    click(panel,channelKey(reader),0);
    assert(!audible(reader));
    press(panel,'l');
    assert(!audio.linked && ![PanelDefaults.standardUserDefaults boolForKey:@"LinkedJobs"]);
    press(panel,'l');
    assert(audio.linked && !audio.solo && !audio.queue);
}

static NSEvent *ringPointer(Panel *panel,NSPoint center,CGFloat degrees,NSEventModifierFlags flags){
    CGFloat angle=degrees*M_PI/180;
    return pointer(panel,P(center.x+49*sin(angle),center.y-49*cos(angle)),flags,1);
}

static void scrollAt(Panel *panel,NSPoint point,CGScrollEventUnit unit,int amount,BOOL momentum){
    NSPoint p=[panel convertPoint:point toView:nil];
    CGEventRef wheel=CGEventCreateScrollWheelEvent(NULL,unit,1,amount);
    assert(wheel);
    CGEventSetLocation(wheel,CGPointZero);
    CGFloat top=[NSEvent eventWithCGEvent:wheel].locationInWindow.y;
    CGEventSetLocation(wheel,P(p.x,top-p.y));
    if(momentum)CGEventSetIntegerValueField(wheel,kCGScrollWheelEventMomentumPhase,kCGMomentumScrollPhaseContinue);
    NSEvent *event=[NSEvent eventWithCGEvent:wheel];
    CFRelease(wheel);
    assert(event.hasPreciseScrollingDeltas==(unit==kCGScrollEventUnitPixel));
    assert((event.momentumPhase!=NSEventPhaseNone)==momentum && NSEqualPoints(event.locationInWindow,p));
    [panel scrollWheel:event];
}

static void checkRing(Panel *panel,int i,NSPoint center){
    int midpoint=isPan(i)?0:50,step=isPan(i)?20:10;
    for(int direction=-1;direction<=1;direction+=2){
        for(int n=-5;n<=5;n++){
            NSEvent *event=ringPointer(panel,center,direction*n*27,0);
            if(n==-5)[panel mouseDown:event];else [panel mouseDragged:event];
            assert(setting(i)==midpoint+direction*n*step);
        }
        const int gap[]={150,170,180,190,225,190,180,170,150,135};
        for(size_t n=0;n<sizeof(gap)/sizeof(*gap);n++){
            [panel mouseDragged:ringPointer(panel,center,direction*gap[n],0)];
            assert(setting(i)==midpoint+direction*5*step);
        }
        NSEvent *resume=ringPointer(panel,center,direction*108,0);
        [panel mouseDragged:resume];
        [panel mouseUp:resume];
        assert(setting(i)==midpoint+direction*4*step);
    }
    [panel mouseDown:ringPointer(panel,center,81,0)];
    [panel mouseDragged:pointer(panel,center,0,1)];
    [panel mouseUp:pointer(panel,center,0,1)];
    assert(setting(i)==midpoint+3*step);
    for(int angle=165;angle<=195;angle+=15){
        NSEvent *event=ringPointer(panel,center,angle,0);
        [panel mouseDown:event];
        [panel mouseUp:event];
        assert(setting(i)==midpoint+3*step);
    }
    for(int direction=-1;direction<=1;direction+=2){
        NSEvent *end=ringPointer(panel,center,150*direction,0);
        [panel mouseDown:end];
        [panel mouseUp:end];
        assert(setting(i)==midpoint+direction*5*step);
    }
    NSEvent *noon=ringPointer(panel,center,0,0);
    [panel mouseDown:noon];
    [panel mouseUp:noon];
    assert(setting(i)==midpoint);
    [panel mouseDown:ringPointer(panel,center,-81,NSEventModifierFlagShift)];
    assert(setting(i)==midpoint);
    [panel mouseDragged:ringPointer(panel,center,27,NSEventModifierFlagShift)];
    assert(setting(i)==midpoint+step);
    [panel mouseDragged:noon];
    [panel mouseUp:noon];
    assert(setting(i)==midpoint);
}

static void checkDialCenter(Panel *panel,int i,NSPoint center){
    int before=setting(i),delta=isPan(i)?16:8;
    [panel mouseDown:pointer(panel,center,0,1)];
    [panel mouseDragged:pointer(panel,P(center.x+3,center.y-10),0,1)];
    assert(setting(i)==before+delta);
    [panel mouseDragged:pointer(panel,P(center.x+25,center.y-10),0,1)];
    assert(setting(i)==before+delta);
    scrollAt(panel,center,kCGScrollEventUnitLine,1,NO);
    assert(setting(i)==before+delta);
    [panel mouseDragged:pointer(panel,center,0,1)];
    [panel mouseUp:pointer(panel,center,0,1)];
    assert(setting(i)==before);
    scrollAt(panel,center,kCGScrollEventUnitLine,1,NO);
    assert(setting(i)==before+1);
    NSRect art=cutawayArtFrame();
    scrollAt(panel,P(NSMidX(art),NSMidY(art)),kCGScrollEventUnitLine,-1,NO);
    assert(setting(i)==before+1);
    scrollAt(panel,center,kCGScrollEventUnitLine,-1,NO);
    assert(setting(i)==before);
    scrollAt(panel,center,kCGScrollEventUnitPixel,10,NO);
    assert(setting(i)==before+2);
    scrollAt(panel,center,kCGScrollEventUnitPixel,10,YES);
    assert(setting(i)==before+2);
    scrollAt(panel,center,kCGScrollEventUnitPixel,-10,NO);
    assert(setting(i)==before);
}

static void checkDials(Panel *panel,int row){
    const int savedIndex[]={5,1,2,4};
    for(int field=0;field<rowControls;field++){
        NSRect dial=cutawayDial(field);
        NSPoint center=P(NSMidX(dial),NSMidY(dial));
        int i=control(row,field),before=setting(i);
        [panel mouseDown:pointer(panel,center,0,1)];
        assert(setting(i)==before);
        for(int direction=-1;direction<=1;direction+=2){
            NSPoint target=P(center.x,center.y-200*direction);
            [panel mouseDragged:pointer(panel,target,0,1)];
            assert(setting(i)==(direction>0?100:isPan(i)?-100:0));
        }
        [panel mouseUp:pointer(panel,center,0,1)];
        NSArray *rows=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
        assert([rows[row][savedIndex[field]] intValue]==100);
        NSRect readout=cutawayReadout(field);
        NSPoint value=P(NSMidX(readout),NSMidY(readout));
        [panel mouseDown:pointer(panel,value,0,1)];
        assert(setting(i)==100);
        for(int dx=1;dx<=5;dx++)
            [panel mouseDragged:pointer(panel,P(value.x-dx,value.y),NSEventModifierFlagShift,1)];
        assert(setting(i)==(isPan(i)?98:99));
        NSEvent *end=pointer(panel,P(value.x-10,value.y+10),0,1);
        [panel mouseDragged:end];
        [panel mouseUp:end];
        rows=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
        assert(setting(i)==(isPan(i)?90:95) && [rows[row][savedIndex[field]] intValue]==setting(i));
        if(isPan(i)){
            NSEvent *event=pointer(panel,center,0,2);
            [panel mouseDown:event];
            [panel mouseUp:event];
            rows=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
            assert(!setting(i) && ![rows[row][savedIndex[field]] intValue]);
        }
        checkRing(panel,i,center);
        checkDialCenter(panel,i,center);
        adjust(i,before);
    }
}

static void checkCutawayInput(Panel *panel){
    assert([panel cutawayRow]==-1 && !audio.playing);
    storeMix();
    NSArray *initial=[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"];
    int tape=slotForModel(tapeUnit),pan=control(tape,rowPan),savedPan=setting(pan);
    adjust(pan,-26);
    NSRect overlap=NSIntersectionRect(cabinetFrame(tapeUnit),cutawayReadout(rowPan));
    assert(!NSIsEmptyRect(overlap));
    click(panel,overlap,0);
    NSEvent *second=pointer(panel,P(NSMidX(overlap),NSMidY(overlap)),0,2);
    [panel mouseDown:second];
    [panel mouseUp:second];
    assert([panel cutawayRow]==tape && setting(pan)==-26);
    press(panel,27);
    adjust(pan,savedPan);
    for(int i=0;i<channels;i++){
        BOOL enabled=audio.strip[i].enabled;
        click(panel,cabinetFrame(slotModel[i]),0);
        assert([panel cutawayRow]==i && audio.strip[i].enabled==enabled);
        checkDials(panel,i);
        assert(!audio.playing && !audio.solo && audio.linked);
        if(i%2)press(panel,27);
        else click(panel,cutawayBack(),0);
        assert([panel cutawayRow]==-1);
    }
    storeMix();
    assert([initial isEqual:[PanelDefaults.standardUserDefaults arrayForKey:@"MixerRows"]]);
    int reader=slotForModel(cardReader);
    press(panel,' ');
    press(panel,'1'+reader);
    click(panel,cabinetFrame(mainframe),0);
    assert([panel cutawayRow]==slotForModel(mainframe) && audio.solo==reader+1);
    press(panel,27);
    assert([panel cutawayRow]==-1 && audio.solo==reader+1);
    press(panel,27);
    assert(!audio.solo);
    click(panel,cabinetFrame(cardReader),0);
    assert([panel cutawayRow]==reader && !audible(reader));
    checkSwitches(panel);
    checkFaders(panel,globalControls);
    NSRect r=cutawayDial(rowActivity);
    NSPoint point=P(NSMidX(r),NSMidY(r));
    [panel mouseDown:pointer(panel,point,0,1)];
    press(panel,'m');
    assert([panel cutawayRow]==-1 && audio.playing);
    int before=audio.strip[reader].activity;
    NSEvent *end=pointer(panel,P(point.x,point.y-80),0,1);
    [panel mouseDragged:end];
    [panel mouseUp:end];
    assert(audio.strip[reader].activity==before);
    NSRect trackRect=track(control(reader,rowActivity));
    click(panel,NSInsetRect(trackRect,0,-1),0);
    press(panel,'m');
    assert([panel cutawayRow]==reader && audio.strip[reader].activity==50);
    press(panel,'c');
    assert(compact && [panel cutawayRow]==-1 && audio.playing);
    press(panel,'c');
    assert(!compact && [panel cutawayRow]==reader && audio.playing);
    click(panel,cutawayBack(),0);
    assert([panel cutawayRow]==-1 && audio.playing && !audible(reader));
    scrollAt(panel,point,kCGScrollEventUnitLine,1,NO);
    assert(audio.strip[reader].activity==50);
    press(panel,' ');
    restoreMix(initial,@YES);
    storeMix();
}

static void checkNoRedraw(SilentPanel *panel){
    panel.needsDisplay=NO;
    panel.invalidations=0;
    [panel refreshScope];
    assert(!panel.invalidations && !panel.needsDisplay);
}

static void checkIdle(SilentPanel *panel){
    audio.scope=(Scope){0};
    for(int i=0;i<32;i++)[panel refreshScope];
    audio.scope.peaks[slotForModel(mainframe)]=.05f;
    checkNoRedraw(panel);
}

static void checkLamp(Panel *panel,NSBitmapImageRep *image,BOOL lit){
    NSRect rect=NSIntegralRect([panel activityLamp]);
    assert(NSContainsRect(panel.bounds,rect));
    NSUInteger pixel[4];
    [image getPixel:pixel atX:NSMidX(rect) y:NSMidY(rect)];
    assert((MAX(pixel[0],pixel[1])>170)==lit);
    assert(pixel[1]>pixel[0] && pixel[1]>pixel[2]);
    checkRedraw(panel,image,rect);
}

static void checkLampOnly(SilentPanel *panel,BOOL lit){
    panel.needsDisplay=NO;
    panel.invalidations=panel.lampInvalidations=0;
    [panel refreshScope];
    assert(panel.invalidations==1 && panel.lampInvalidations==1);
    checkLamp(panel,capture(panel,panel.bounds),lit);
    checkNoRedraw(panel);
}

static void checkCabinetLayout(void){
    const int order[]={cardReader,relayComputer,winchester,mainframe,scsiDrive,tapeUnit,dotMatrix};
    assert(fabs(NSMidX(cabinetFrame(mainframe))-NSMidX(displayGlass()))<.01);
    NSRect previous=NSZeroRect,previousKey=NSZeroRect;
    for(int i=0;i<count;i++){
        int row=slotForModel(order[i]);
        NSRect frame=cabinetFrame(order[i]),target=cabinetTarget(row),key=channelKey(row);
        assert(NSContainsRect(target,frame) && NSContainsRect(unitBounds(order[i]),target));
        assert(NSContainsRect(displayGlass(),target) && NSContainsRect(panelBounds(),key));
        assert(NSMidX(frame)>NSMinX(key) && NSMidX(frame)<NSMaxX(key));
        if(i){
            assert(fabs(NSMinX(frame)-NSMaxX(previous)-18)<.01);
            assert(NSMaxY(frame)==NSMaxY(previous));
            assert(!NSIntersectsRect(cabinetTarget(slotForModel(order[i-1])),target));
            assert(NSMinX(key)>NSMaxX(previousKey));
        }
        previous=frame;
        previousKey=key;
    }
    assert(NSContainsRect(displayGlass(),busBounds()));
    assert(NSContainsRect(cutawayGlass(),cutawayBack()) && NSContainsRect(cutawayGlass(),cutawayArtFrame()));
    for(int i=0;i<rowControls;i++){
        NSRect dial=cutawayDial(i),readout=cutawayReadout(i);
        assert(NSContainsRect(panelBounds(),dial) && !NSIntersectsRect(dial,cutawayGlass()));
        assert(NSContainsRect(cutawayGlass(),readout) && !NSIntersectsRect(readout,cutawayArtFrame()));
        assert(!NSIntersectsRect(readout,cutawayBack()));
        for(int j=0;j<i;j++)assert(!NSIntersectsRect(dial,cutawayDial(j)));
    }
}

static BOOL brightened(NSBitmapImageRep *idle,NSBitmapImageRep *live,NSRect area){
    int brighter=0;
    for(int y=NSMinY(area);y<NSMaxY(area);y++)for(int x=NSMinX(area);x<NSMaxX(area);x++){
        NSUInteger before[4],after[4];
        [idle getPixel:before atX:x y:y];
        [live getPixel:after atX:x y:y];
        if(after[1]>before[1]+16 && ++brighter>=20)return YES;
    }
    return NO;
}

static void checkCabinetColors(NSBitmapImageRep *image,int model){
    NSRect r=NSInsetRect(cabinetFrame(model),8,8);
    int bright=0,neutral=0;
    for(int y=NSMinY(r);y<NSMaxY(r);y+=3)for(int x=NSMinX(r);x<NSMaxX(r);x+=3){
        NSUInteger pixel[4];
        [image getPixel:pixel atX:x y:y];
        if(pixel[0]<45 && pixel[2]<45 && abs((int)pixel[0]-(int)pixel[1])<10)neutral++;
        if(MAX(pixel[0],pixel[1])>90)bright++;
    }
    assert(bright>20 && neutral>20);
}

static void checkDrawing(SilentPanel *panel){
    int relays=slotForModel(relayComputer);
    audio.playing=audio.linked=true;
    NSBitmapImageRep *idle=capture(panel,panel.bounds);
    audio.scope.jobNumber=1;
    audio.scope.jobRows=1u<<relays;
    audio.scope.motion[relays]=(Motion){.model=relayComputer,.contacts=0x52416};
    audio.scope.peaks[relays]=.2f;
    panel.lampInvalidations=0;
    panel.dirtyBus=NSZeroRect;
    [panel refreshScope];
    assert(panel.lampInvalidations==1 && NSContainsRect(panel.dirtyBus,linkBounds(relayComputer)));
    assert(!NSIntersectsRect(panel.dirtyBus,unitBounds(dotMatrix)));
    NSBitmapImageRep *full=capture(panel,panel.bounds);
    checkLamp(panel,full,YES);
    checkCabinetColors(full,mainframe);
    checkCabinetColors(full,relayComputer);
    checkKeys(panel,full,1u<<relays);
    checkRedraw(panel,full,displayGlass());
    checkRedraw(panel,full,jobLabel());
    assert(brightened(idle,full,cabinetFrame(relayComputer)));
    assert(!brightened(idle,full,NSInsetRect(cabinetFrame(cardReader),8,8)));
    NSRect link=NSIntersectionRect(unitBounds(winchester),busBounds());
    assert(brightened(idle,full,link));
    checkRedraw(panel,full,busBounds());
    checkRedraw(panel,full,linkBounds(relayComputer));
    for(int model=0;model<count;model++){
        NSRect unit=unitBounds(model);
        assert(NSContainsRect(displayGlass(),unit));
        checkRedraw(panel,full,unit);
    }
    checkRedraw(panel,full,channelKey(relays));
    [panel toggleMixer:nil];
    for(int linked=0;linked<=1;linked++){
        audio.linked=linked;
        for(int on=0;on<=1;on++){
            audio.playing=on;
            [panel refreshScope];
            full=capture(panel,panel.bounds);
            checkLamp(panel,full,on && linked);
            int first=slotForModel(cardReader),last=slotForModel(dotMatrix);
            NSRect meters=NSUnionRect(channelDisplay(first),channelDisplay(last));
            meters.size.height++;
            checkRedraw(panel,full,meters);
            checkRedraw(panel,full,meterStrip(relays));
            checkRedraw(panel,full,NSUnionRect(channelKey(first),channelKey(last)));
            NSUInteger pixel[4];
            NSRect r=meterStrip(relays);
            [full getPixel:pixel atX:NSMinX(r)+3 y:NSMidY(r)];
            assert((MAX(pixel[0],pixel[1])>200)==on);
        }
    }
    audio.scope=(Scope){0};
    for(int i=0;i<48;i++)[panel refreshScope];
    checkNoRedraw(panel);
    audio.scope.peaks[relays]=.2f;
    [panel refreshScope];
    assert(panel.invalidations==1);
    checkNoRedraw(panel);
    [panel toggleMixer:nil];
    audio.linked=false;
    audio.scope.jobNumber=audio.scope.jobRows=0;
    [panel refreshScope];
    for(int step=0;step<4;step++){
        audio.scope.motion[relays].busy=step==0;
        audio.scope.motion[relays].energy=step==2?.25f:0;
        panel.dirtyKeys=panel.lampInvalidations=0;
        [panel refreshScope];
        assert(panel.dirtyKeys&(1u<<relays));
        assert(panel.lampInvalidations==1);
        full=capture(panel,panel.bounds);
        checkLamp(panel,full,step%2==0);
        assert(!brightened(idle,full,link));
        checkKeys(panel,full,step%2?0:1u<<relays);
    }
    audio.linked=true;
    checkIdle(panel);
}

static void checkConcurrentJobs(SilentPanel *panel){
    int intensity=setting(intensityControl);
    adjust(intensityControl,75);
    int relay=slotForModel(relayComputer),printer=slotForModel(dotMatrix);
    unsigned left=1u<<relay,right=1u<<printer,disk=1u<<slotForModel(scsiDrive);
    const unsigned stageMasks[]={left|right,left|disk,left,left|right,right,left|right,0};
    audio.scope=(Scope){.jobNumber=23};
    [panel refreshScope];
    NSBitmapImageRep *idle=capture(panel,panel.bounds),*previous=idle;
    audio.scope.motion[relay]=(Motion){.model=relayComputer,.busy=true,.contacts=0x52416};
    audio.scope.motion[printer]=(Motion){.model=dotMatrix,.position=.65f,.energy=.3f};
    for(size_t n=0;n<sizeof(stageMasks)/sizeof(*stageMasks);n++) @autoreleasepool {
        unsigned old=audio.scope.jobRows,current=stageMasks[n],changed=old^current;
        audio.scope.jobRows=current;
        panel.dirtyKeys=panel.lampInvalidations=panel.headerInvalidations=0;
        panel.dirtyBus=NSZeroRect;
        [panel refreshScope];
        assert(panel.dirtyKeys==changed && panel.headerInvalidations==1);
        assert(panel.lampInvalidations==((old==0)!=(current==0)));
        NSBitmapImageRep *full=capture(panel,panel.bounds);
        checkKeys(panel,full,current);
        checkLamp(panel,full,current!=0);
        assert(brightened(previous,full,jobLabel()) || brightened(full,previous,jobLabel()));
        previous=full;
        checkRedraw(panel,full,jobLabel());
        checkRedraw(panel,full,busBounds());
        for(int i=0;i<channels;i++)if(changed&(1u<<i)){
            NSRect link=linkBounds(slotModel[i]);
            assert(NSContainsRect(panel.dirtyBus,link));
            if((old&(1u<<i)) && (current&(current-1)))
                assert(!brightened(idle,full,cabinetFrame(slotModel[i])));
            checkRedraw(panel,full,link);
            checkRedraw(panel,full,unitBounds(slotModel[i]));
            checkRedraw(panel,full,channelKey(i));
        }
        panel.headerInvalidations=0;
        for(int tick=0;tick<20;tick++)[panel refreshScope];
        assert(!panel.headerInvalidations);
        NSBitmapImageRep *steady=capture(panel,panel.bounds);
        NSRect west=NSIntersectionRect(unitBounds(winchester),busBounds());
        NSRect east=NSIntersectionRect(unitBounds(scsiDrive),busBounds());
        assert(brightened(idle,steady,west)==((current&left)!=0));
        assert(brightened(idle,steady,east)==((current&(right|disk))!=0));
        if(!(current&left))checkRedraw(panel,idle,unitBounds(relayComputer));
        if(!(current&right))checkRedraw(panel,idle,unitBounds(dotMatrix));
    }
    checkRedraw(panel,idle,displayGlass());
    checkNoRedraw(panel);
    checkIdle(panel);
    adjust(intensityControl,intensity);
}

static void checkAccents(NSBitmapImageRep *image){
    int blue=0,mint=0,red=0;
    NSRect screen=cutawayGlass();
    for(int y=NSMinY(screen);y<NSMaxY(screen);y+=2)
        for(int x=NSMinX(screen);x<NSMaxX(screen);x+=2){
            NSUInteger pixel[4];
            [image getPixel:pixel atX:x y:y];
            if(pixel[2]>pixel[0]+50 && pixel[2]>pixel[1]+20)blue++;
            if(pixel[1]>pixel[0]+50 && pixel[1]>pixel[2]+15)mint++;
            if(pixel[0]>pixel[1]+50 && pixel[0]>pixel[2]+30)red++;
        }
    assert(blue>5 && mint>5 && red>5);
}

static void checkCutawayDrawing(SilentPanel *panel){
    NSRect art=NSIntegralRect(cutawayArtFrame());
    for(int row=0;row<channels;row++) @autoreleasepool {
        int model=slotModel[row],other=slotForModel(model==mainframe?scsiDrive:mainframe);
        BOOL enabled=audible(row);
        click(panel,cabinetFrame(model),0);
        assert([panel cutawayRow]==row && audio.playing);
        if(!enabled)click(panel,channelKey(row),0);
        checkIdle(panel);
        NSBitmapImageRep *idle=capture(panel,panel.bounds);
        panel.dirtyArt=NO;
        audio.scope.motion[other]=(Motion){.model=slotModel[other],.busy=true};
        [panel refreshScope];
        assert(!panel.dirtyArt);
        audio.scope.motion[other].busy=false;
        audio.scope.motion[row]=(Motion){.model=model,.busy=true,.speed=1,.position=.73f,.energy=.8f,.contacts=0x52416};
        [panel refreshScope];
        assert(panel.dirtyArt);
        NSBitmapImageRep *full=capture(panel,panel.bounds);
        checkAccents(full);
        checkLamp(panel,full,YES);
        checkKeys(panel,full,1u<<row);
        assert(brightened(idle,full,art));
        checkRedraw(panel,full,art);
        if(model==mainframe){
            checkRedraw(panel,full,cutawayBack());
            for(int i=0;i<rowControls;i++)
                checkRedraw(panel,full,NSUnionRect(cutawayDial(i),cutawayReadout(i)));
        }
        checkIdle(panel);
        if(!enabled)click(panel,channelKey(row),0);
        click(panel,cutawayBack(),0);
        assert([panel cutawayRow]==-1);
    }
}

static void checkCompactTargets(Panel *panel){
    NSRect volume=NSInsetRect(track(masterControl),-16,-21);
    assert(NSContainsRect(panel.bounds,volume) && !NSIntersectsRect(compactKey(),powerKey()));
    assert(!NSIntersectsRect(compactKey(),volume) && !NSIntersectsRect(powerKey(),volume));
    panel.needsDisplay=NO;
    for(int y=4;y<compactHeight;y+=9)for(int x=4;x<compactWidth;x+=9){
        NSPoint p=P(x,y);
        if(NSPointInRect(p,compactKey()) || NSPointInRect(p,powerKey()) || NSPointInRect(p,volume))continue;
        click(panel,R(x-.5,y-.5,1,1),0);
        if(!compact || panel.needsDisplay){
            fprintf(stderr,"Unexpected compact control at (%d, %d)\n",x,y);
            exit(1);
        }
    }
}

static void checkCompactVolume(Panel *panel){
    int volume=audio.volume,fan=audio.fan,intensity=audio.intensity;
    Cabinet *cabinet=[[Cabinet alloc] initWithFrame:R(0,0,compactWidth*1.25,compactHeight*1.25)];
    [cabinet addSubview:panel];
    cabinet.needsLayout=YES;
    [cabinet layoutSubtreeIfNeeded];
    assert(NSEqualRects(panel.frame,cabinet.bounds) && NSEqualRects(panel.bounds,panelBounds()));
    checkFaders(panel,globalControls);
    [panel removeFromSuperview];
    panel.frame=panel.bounds=panelBounds();
    NSRect r=track(masterControl);
    [panel mouseDown:pointer(panel,P(thumb(masterControl,r),NSMinY(r)),0,1)];
    [panel mouseDragged:pointer(panel,P(NSMidX(r),NSMinY(r)),0,1)];
    assert(audio.volume==50);
    press(panel,'m');
    assert(!compact && audio.playing);
    NSEvent *end=pointer(panel,P(NSMaxX(r),NSMinY(r)),0,1);
    [panel mouseDragged:end];
    [panel mouseUp:end];
    assert(audio.volume==50);
    press(panel,NSUpArrowFunctionKey);
    assert(audio.volume==55);
    press(panel,'m');
    assert(compact && audio.volume==55);
    press(panel,NSDownArrowFunctionKey);
    assert(audio.volume==50 && audio.fan==fan && audio.intensity==intensity);
    adjust(masterControl,volume);
}

static void checkCompact(SilentPanel *panel){
    NSRect full=panelBounds();
    int relay=slotForModel(relayComputer),reader=slotForModel(cardReader);
    press(panel,'c');
    assert(compact && [PanelDefaults.standardUserDefaults boolForKey:@"CompactMode"]);
    assert(NSEqualRects(panel.bounds,R(0,0,compactWidth,compactHeight)) && NSEqualSizes(panel.frame.size,panelBounds().size));
    checkLayout(panelBounds().size,NO,NSEdgeInsetsZero);
    checkLayout(NSMakeSize(1440,900),YES,NSEdgeInsetsMake(66,0,0,0));
    checkCompactTargets(panel);
    click(panel,powerKey(),0);
    assert(!audio.playing);
    click(panel,powerKey(),0);
    assert(audio.playing);
    checkFaders(panel,globalControls);
    checkCompactVolume(panel);
    audio.scope.jobNumber++;
    audio.scope.jobRows=1u<<relay;
    checkLampOnly(panel,YES);
    click(panel,powerKey(),0);
    checkLamp(panel,capture(panel,panel.bounds),NO);
    click(panel,powerKey(),0);
    checkLampOnly(panel,YES);
    audio.scope.jobRows|=1u<<slotForModel(dotMatrix);
    checkNoRedraw(panel);
    audio.scope.jobRows&=~(1u<<relay);
    checkNoRedraw(panel);
    audio.scope.peaks[relay]=.4f;
    audio.scope.motion[relay].busy=YES;
    checkNoRedraw(panel);
    audio.scope.jobRows=0;
    checkLampOnly(panel,NO);
    audio.scope.jobRows=1u<<relay;
    checkLampOnly(panel,YES);
    audio.scope=(Scope){0};
    audio.scope.motion[slotForModel(mainframe)].busy=YES;
    checkNoRedraw(panel);
    audio.scope=(Scope){0};
    audio.scope.motion[reader].busy=YES;
    checkLampOnly(panel,NO);
    audio.scope=(Scope){0};
    checkNoRedraw(panel);
    NSBitmapImageRep *image=capture(panel,panel.bounds);
    checkRedraw(panel,image,compactKey());
    checkRedraw(panel,image,powerKey());
    press(panel,'1'+reader);
    assert(audio.solo==reader+1 && !audio.strip[reader].enabled);
    checkRedraw(panel,image,panel.bounds);
    checkCompactTargets(panel);
    press(panel,' ');
    assert(!audio.playing && audio.solo==reader+1);
    press(panel,' ');
    assert(audio.playing && audio.solo==reader+1);
    press(panel,'c');
    assert(!compact && audio.solo==reader+1);
    press(panel,'c');
    assert(compact && audio.solo==reader+1);
    press(panel,'m');
    assert(!compact && NSEqualRects(panel.bounds,full) && audio.playing && audio.solo==reader+1);
    assert([PanelDefaults.standardUserDefaults boolForKey:@"CompactMode"]);
    checkFaders(panel,control(1,0));
    click(panel,mixerKey(),0);
    assert(compact && audio.playing && audio.solo==reader+1 && audio.linked);
    press(panel,27);
    assert(compact && !audio.solo && !audible(reader));
    press(panel,'m');
    assert(!compact);
    press(panel,27);
    assert(compact);
    click(panel,compactKey(),0);
    assert(!compact && ![PanelDefaults.standardUserDefaults boolForKey:@"CompactMode"]);
    assert(NSEqualRects(panel.bounds,full) && NSEqualSizes(panel.frame.size,full.size));
    click(panel,compactKey(),0);
    assert(compact);
    [panel toggleCompact:nil];
    assert(!compact && audio.playing);
    checkLamp(panel,capture(panel,panel.bounds),NO);
}

int main(void){
    @autoreleasepool {
        NSEdgeInsets toolbar=NSEdgeInsetsMake(66,0,0,0);
        assert(NSEqualRects(panelBounds(),R(0,0,1000,720)));
        checkLayout(panelBounds().size,NO,toolbar);
        checkLayout(NSMakeSize(2560,1440),YES,toolbar);
        checkLayout(NSMakeSize(1440,900),YES,NSEdgeInsetsZero);
        checkLayout(NSMakeSize(1024,768),YES,toolbar);
        checkLayout(NSMakeSize(3440,1440),YES,NSEdgeInsetsZero);
        checkCabinetLayout();
        checkMixSettings();
        SilentPanel *panel=[[SilentPanel alloc] initWithFrame:panelBounds()];
        checkInput(panel);
        checkCutawayInput(panel);
        for(NSAppearanceName name in @[NSAppearanceNameAqua,NSAppearanceNameDarkAqua]) @autoreleasepool {
            panel.appearance=[NSAppearance appearanceNamed:name];
            checkDrawing(panel);
            checkConcurrentJobs(panel);
            checkCutawayDrawing(panel);
            checkCompact(panel);
        }
        puts("Job path, concurrent stages, multicolor cutaways, mixer, solo, fullscreen, compact mode, activity lamp, idle and clipped redraws in both themes OK");
    }
    return 0;
}
