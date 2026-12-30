#pragma once

static NSRect cutawayGlass(void){return NSInsetRect(displayGlass(),117,0);}
static NSRect cutawayBack(void){return R(165,88,129,44);}
static NSRect cutawayArtFrame(void){return R(300,175,400,240);}
static NSRect cutawayDial(int field){
    return R(field<rowVolume?32:856,150+168*(field%2),112,112);
}
static NSRect cutawayReadout(int field){
    return R(field<rowVolume?174:701,143+168*(field%2),125,128);
}
static int cutawayFieldAt(NSPoint p){
    for(int field=0;field<rowControls;field++)
        if(NSPointInRect(p,cutawayDial(field)) || NSPointInRect(p,cutawayReadout(field)))return field;
    return -1;
}

static const CGFloat dialSweep=1.5*M_PI;
typedef struct {
    enum { chooseAxis, dragHorizontal, dragVertical, turnKnob } mode;
    NSPoint previous;
    CGFloat position;
} DialDrag;

static CGFloat dialPosition(int field,int value){
    return field==rowPan?(value+100)/200.:value/100.;
}
static int dialSetting(int field,DialDrag drag){
    CGFloat t=MIN(1,MAX(0,drag.position));
    return lround(field==rowPan?t*200-100:t*100);
}
static NSPoint dialVector(int field,NSPoint p){
    NSRect r=cutawayDial(field);
    return P(p.x-NSMidX(r),NSMidY(r)-p.y);
}
static DialDrag beginDial(int field,int value,NSPoint p,BOOL fine){
    NSPoint v=dialVector(field,p);
    DialDrag drag={chooseAxis,v,dialPosition(field,value)};
    if(NSPointInRect(p,cutawayDial(field)) && hypot(v.x,v.y)>=16){
        CGFloat angle=atan2(v.x,v.y);
        if(fabs(angle)<=dialSweep/2+M_PI/8){
            drag.mode=turnKnob;
            if(!fine)drag.position=.5+angle/dialSweep;
        }
    }
    return drag;
}
static void moveDial(DialDrag *drag,int field,NSPoint p,BOOL fine){
    NSPoint v=dialVector(field,p),last=drag->previous;
    CGFloat x=v.x-last.x,y=v.y-last.y;
    if(drag->mode==chooseAxis){
        if(MAX(fabs(x),fabs(y))<1)return;
        drag->mode=fabs(x)>fabs(y)?dragHorizontal:dragVertical;
    }
    drag->previous=v;
    CGFloat precision=fine?.25:1;
    if(drag->mode==turnKnob){
        if(hypot(v.x,v.y)<10 || hypot(last.x,last.y)<10)return;
        CGFloat delta=remainder(atan2(v.x,v.y)-atan2(last.x,last.y),2*M_PI);
        // Keep overtravel in the blank arc so crossing six o’clock cannot wrap the value.
        CGFloat gap=2*M_PI/dialSweep-1;
        drag->position=MIN(1+gap,MAX(-gap,drag->position+precision*delta/dialSweep));
    }else{
        CGFloat delta=drag->mode==dragHorizontal?x:y;
        drag->position=MIN(1,MAX(0,drag->position+precision*.008*delta));
    }
}

static NSDictionary *displayStyle(CGFloat size,unsigned rgb){
    return @{NSFontAttributeName:[NSFont fontWithName:@"HelveticaNeue" size:size],
             NSForegroundColorAttributeName:color(rgb),NSKernAttributeName:@(size*.05)};
}
static void displayBezel(NSRect glass,BOOL dark){
    NSRect r=NSInsetRect(glass,-6,-6);
    box(NSOffsetRect(r,0,1.5),14,dark?0x565c5b:0xfffdf2);
    box(r,14,dark?0x111215:0x77776f);
    gradient(NSInsetRect(r,1,1),13,0x191a1e,0x363638);
    box(NSInsetRect(glass,-2,-2),10,0x09090d);
}
static void displayBadge(NSString *text,NSPoint center,CGFloat size){
    NSRect frame=R(center.x-18,center.y-12,36,24);
    [color(phosphor.text) setStroke];
    [shape(NSInsetRect(frame,.5,.5),1) stroke];
    keyTitle(text,center,displayStyle(size,phosphor.bright),0);
}
static void displayStatus(NSString *text,CGFloat right,CGFloat y,unsigned rgb){
    NSDictionary *style=displayStyle(15,rgb);
    CGFloat w=[text sizeWithAttributes:style].width;
    keyTitle(text,P(right-w/2,y),style,0);
    box(R(right-w-19,y-4,8,8),1,rgb);
}
static void displayArrow(CGFloat x,CGFloat y,int sign,unsigned rgb){
    line(x-7*sign,y,x+7*sign,y,rgb,1.65);
    line(x+7*sign,y,x+1*sign,y-6,rgb,1.65);
    line(x+7*sign,y,x+1*sign,y+6,rgb,1.65);
}
static void displayOperation(int model,CGFloat x,CGFloat y,CGFloat size){
    NSString *name=titles[model].uppercaseString,*action=stages[model];
    NSDictionary *left=displayStyle(size,phosphor.text),*right=displayStyle(size,phosphor.bright);
    CGFloat a=[name sizeWithAttributes:left].width,b=[action sizeWithAttributes:right].width;
    keyTitle(name,P(x-b/2-21,y),left,0);
    displayArrow(x+(a-b)/2,y,1,phosphor.glow);
    keyTitle(action,P(x+a/2+21,y),right,0);
}
static void drawCutawayHeader(int row,BOOL working,BOOL failed){
    NSRect back=cutawayBack();
    CGFloat y=NSMidY(back);
    CGFloat x=keyTitle(@"JOB PATH",P(NSMidX(back),y),displayStyle(14,phosphor.accent[0]),25);
    displayArrow(x+7,y,-1,phosphor.accent[0]);
    CGFloat left=keyTitle(titles[slotModel[row]].uppercaseString,P(500,y),displayStyle(19,phosphor.bright),49);
    displayBadge(unitNumber(row),P(left+18,y),16);
    BOOL enabled=audible(row);
    NSString *status=failed?@"ERROR":!enabled?@"OFF":!audio.playing?@"STANDBY":working?stages[slotModel[row]]:@"IDLE";
    displayStatus(status,819,y,failed?phosphor.accent[3]:working?phosphor.accent[1]:phosphor.text);
}

static void drawDial(NSRect rect,int field,CGFloat t,BOOL dark,BOOL pressed){
    static const unsigned top[]={0x64c7ff,0x57e8b4,0xffffff,0xff7f77};
    static const unsigned bottom[]={0x2196ea,0x0cbc82,0xe3e4e8,0xf2463f};
    static const unsigned slot[]={0x2388ce,0x17a377,0xcacbd0,0xe43b37};
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,NSMidX(rect),NSMidY(rect));
    unsigned ticks=dark?0xe7e7e4:0x343539;
    for(int n=0;n<=20;n++){
        double a=(n/20.-.5)*dialSweep;
        double x=sin(a),y=-cos(a),r=n%5?49:54;
        cabLine(c,x*46,y*46,x*r,y*r,ticks,n%5?1:1.6);
    }
    NSDictionary *ends=textStyle(11,dark?0xb7bcbb:0x595b58,1,0);
    keyTitle(field==rowPan?@"L":@"−",P(-26,44),ends,0);
    keyTitle(field==rowPan?@"R":@"+",P(26,44),ends,0);
    box(R(-42,-41,84,84),42,dark?0x62666a:0xfffdf5);
    box(R(-42,-42,84,84),42,dark?0x151618:0x4a4b50);
    gradient(R(-40.5,-40.5,81,81),40.5,dark?0x1e2124:0xb8b8b2,dark?0x494d50:0xf9f8f0);
    gradient(R(-39,-38,78,78),39,dark?0x292c2f:0xd6d4cb,dark?0x383c3e:0xeeeade);
    if(pressed)CGContextTranslateCTM(c,0,1.5);
    CGContextSaveGState(c);
    CGContextSetShadowWithColor(c,CGSizeMake(1,3),6,[NSColor.blackColor colorWithAlphaComponent:.37].CGColor);
    box(R(-30,-28,60,60),30,cabinetTone(bottom[field],0x111111,.38));
    CGContextRestoreGState(c);
    box(R(-30,-30,60,60),30,cabinetTone(top[field],0xffffff,.38));
    gradient(R(-30,-28.5,60,58.5),29,top[field],bottom[field]);
    CGContextRotateCTM(c,(t-.5)*dialSweep);
    box(R(-5,-20,10,35),5,cabinetTone(top[field],0xffffff,.45));
    box(R(-5,-21,10,35),5,cabinetTone(slot[field],0x191c27,.22));
    box(R(-5,-19.6,10,33.5),5,slot[field]);
    box(R(-2,-28,4,12),1.5,0x1c2233);
    CGContextRestoreGState(c);
}

static void parameterMarks(int field,CGFloat x,CGFloat y,CGFloat t){
    unsigned hue=phosphor.accent[field],trackColor=phosphor.wire;
    if(field==rowFrequency){
        int n=lround(t*20);
        for(int j=0;j<20;j++){
            BOOL lit=(j+1)*n/20>j*n/20;
            box(R(x+j*5.5,y+(lit?0:8),2.5,lit?16:8),0,lit?hue:trackColor);
        }
    }else if(field==rowActivity){
        line(x,y+15,x+108,y+15,trackColor,1.5);
        if(t>0)for(int j=0;j<5;j++){
            CGFloat a=x+j*22+1,b=a+17*t;
            line(a,y+15,a,y+2,hue,2);
            line(a-1,y+2,b+1,y+2,hue,2);
            line(b,y+2,b,y+15,hue,2);
        }
    }else if(field==rowVolume){
        for(int j=0;j<16;j++){
            CGFloat h=3+j*.85;
            box(R(x+j*7,y+16-h,4,h),0,j+.5<=t*16?hue:trackColor);
        }
    }else{
        line(x+4,y+8,x+104,y+8,trackColor,1.75);
        for(int j=0;j<3;j++)line(x+4+j*50,y+(j==1?0:3),x+4+j*50,y+(j==1?16:13),trackColor,1.5);
        CGFloat thumbX=x+4+100*t;
        line(x+54,y+8,thumbX,y+8,hue,2);
        box(R(thumbX-5,y+3,10,10),5,hue);
    }
}

static void drawReadout(int field,int value,CGFloat t){
    NSRect r=cutawayReadout(field);
    BOOL right=field>=rowVolume,pan=field==rowPan;
    CGFloat edge=right?NSMaxX(r)-4:NSMinX(r)+4;
    NSDictionary *style=displayStyle(15,phosphor.accent[field]);
    CGFloat w=[rowNames[field] sizeWithAttributes:style].width;
    keyTitle(rowNames[field],P(edge+(right?-w:w)/2,NSMinY(r)+13),style,0);
    NSString *number=pan && !value?@"C":[NSString stringWithFormat:@"%02d",abs(value)];
    NSString *symbol=pan?(value<0?@"L":value>0?@"R":@""):@"%";
    NSDictionary *digits=@{NSFontAttributeName:[NSFont fontWithName:@"HelveticaNeue-Thin" size:72],
                           NSForegroundColorAttributeName:color(phosphor.bright),NSKernAttributeName:@(-2)};
    NSDictionary *unit=@{NSFontAttributeName:[NSFont fontWithName:@"HelveticaNeue-Light" size:29],
                         NSForegroundColorAttributeName:color(phosphor.bright)};
    CGFloat width=[number sizeWithAttributes:digits].width;
    CGFloat suffix=[symbol sizeWithAttributes:unit].width;
    CGFloat scale=MIN(1,(NSWidth(r)-6)/(width+suffix));
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,edge-(right?(width+suffix)*scale:0),NSMidY(r)+24);
    CGContextScaleCTM(c,scale,scale);
    [number drawAtPoint:P(pan?suffix:0,-round([digits[NSFontAttributeName] ascender])) withAttributes:digits];
    [symbol drawAtPoint:P(pan?0:width,-round([unit[NSFontAttributeName] ascender])) withAttributes:unit];
    CGContextRestoreGState(c);
    parameterMarks(field,edge-(right?109:0),NSMaxY(r)-21,t);
}
