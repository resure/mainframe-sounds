#import <Cocoa/Cocoa.h>

#define R CGRectMake

static NSColor *paint(unsigned rgb) {
    return [NSColor colorWithSRGBRed:(rgb>>16)/255. green:((rgb>>8)&255)/255. blue:(rgb&255)/255. alpha:1];
}

static void plate(CGRect rect,CGFloat radius,unsigned top,unsigned bottom) {
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    [[NSBezierPath bezierPathWithRoundedRect:rect xRadius:radius yRadius:radius] addClip];
    double scale=fabs(CGContextGetCTM(c).d);
    int start=floor(CGRectGetMinY(rect)*scale),end=ceil(CGRectGetMaxY(rect)*scale);
    CGContextSetShouldAntialias(c,false);
    for(int i=start;i<end;i++){
        double t=(i-start+.5)/(end-start);
        CGContextSetRGBFillColor(c,((1-t)*(top>>16)+t*(bottom>>16))/255.,
            ((1-t)*((top>>8)&255)+t*((bottom>>8)&255))/255.,
            ((1-t)*(top&255)+t*(bottom&255))/255.,1);
        CGContextFillRect(c,R(0,i/scale,128,1/scale));
    }
    CGContextRestoreGState(c);
}

static void trace(CGContextRef c,double x,double y,double u,double v) {
    CGContextMoveToPoint(c,x,y);
    CGContextAddLineToPoint(c,u,v);
    CGContextStrokePath(c);
}

static void panel(CGContextRef c,CGRect rect) {
    CGContextFillRect(c,rect);
    CGContextStrokeRect(c,rect);
}

static void dot(CGContextRef c,double x,double y,double radius) {
    CGContextFillEllipseInRect(c,R(x-radius,y-radius,2*radius,2*radius));
}

static void mainframe(CGContextRef c,int size) {
    BOOL compact=size<96,detail=size>=192;
    double left=compact?35:34,top=compact?33:32,width=compact?20:21,height=compact?42:43;
    double third=left+2*width,controls=47,keys=61;
    CGContextSetLineWidth(c,detail?1.8:compact?2:2.2);
    for(int i=0;i<3;i++){
        double x=left+width*i;
        panel(c,R(x,top,width,height));
        trace(c,x+4,37,x+width-4,37);
        trace(c,x+4,42,x+width-4,42);
    }
    trace(c,third+5,53,third+5,60);
    trace(c,third+6,65,third+width-5,65);
    trace(c,third+6,70,third+width-5,70);
    panel(c,R(left-3,controls,2*width+3,keys-controls));
    panel(c,R(left-5,keys,2*width+7,7));
    CGContextSetFillColorWithColor(c,paint(0x97ffbf).CGColor);
    for(int i=0;i<4;i++)for(int j=0;j<2;j++){
        CGContextSetAlpha(c,(i+j*2)%4==1?.48:1);
        CGContextFillRect(c,R(left+1+i*5,controls+3+j*5,3,3));
    }
    CGContextSetAlpha(c,1);
    dot(c,third-13,54,2.75);
    dot(c,third-5.5,54,2.2);
    CGContextSetLineWidth(c,detail?1.4:1.72);
    if(compact) trace(c,left+1,64.5,third-5,64.5);
    else{
        for(int i=0;i<5;i++) CGContextFillRect(c,R(left+i*5,63.5,3,2));
        trace(c,third-13,64.5,third-4,64.5);
        if(detail) trace(c,third+4,47,third+width-4,47);
    }
}

static void smallMainframe(CGContextRef c,int size) {
    CGContextScaleCTM(c,4,4);
    if(size==16){
        CGContextSetLineWidth(c,2);
        panel(c,R(9,9,14,8));
        trace(c,17,9,17,17);
        trace(c,7,13,13,13);
        trace(c,7,17,9,17);
        CGContextSetFillColorWithColor(c,paint(0x97ffbf).CGColor);
        CGContextFillRect(c,R(20,12,2,2));
        return;
    }
    CGContextSetLineWidth(c,1);
    for(int i=0;i<3;i++){
        double x=8.5+5*i;
        panel(c,R(x,8.5,5,10));
        trace(c,x+1.5,10.5,x+3.5,10.5);
    }
    panel(c,R(7.5,12.5,11,4));
    trace(c,6.5,16.5,19.5,16.5);
    trace(c,20.5,14.5,20.5,16.5);
    CGContextSetFillColorWithColor(c,paint(0x97ffbf).CGColor);
    CGContextFillRect(c,R(9,14,4,1));
    dot(c,16,14.5,.86);
}

static NSData *icon(int size) {
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef c=CGBitmapContextCreate(NULL,size,size,8,0,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    CGContextTranslateCTM(c,0,size);
    CGContextScaleCTM(c,size/128.,-size/128.);
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:c flipped:YES];
    CGContextSaveGState(c);
    CGContextSetShadowWithColor(c,CGSizeMake(0,-size*.02),size*.035,[NSColor colorWithWhite:0 alpha:.38].CGColor);
    [paint(0x928f84) setFill];
    [[NSBezierPath bezierPathWithRoundedRect:R(9,10,110,109) xRadius:24 yRadius:24] fill];
    CGContextRestoreGState(c);
    plate(R(9,9,110,108),24,0xfffef3,0xe4e0d4);
    plate(R(10,11,108,105),23,0xf8f5e9,0xcecabe);
    plate(R(16,17,96,74),14,0x9b988b,0xfffef3);
    plate(R(16,17,96,72),14,0x151716,0x424640);
    plate(R(19,20,90,66),11,0x040e0b,0x172720);
    plate(R(20,22,88,63),10,0x081d18,0x153a2a);
    CGContextSaveGState(c);
    CGContextSetStrokeColorWithColor(c,paint(0x97ffbf).CGColor);
    CGContextSetFillColorWithColor(c,paint(0x0c291f).CGColor);
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    if(size>=64) CGContextSetShadowWithColor(c,CGSizeZero,size*.024,paint(0x2a905c).CGColor);
    CGContextBeginTransparencyLayer(c,NULL);
    if(size>=64) mainframe(c,size);
    else smallMainframe(c,size);
    CGContextEndTransparencyLayer(c);
    CGContextRestoreGState(c);
    int vents=size>32?8:size==16?3:6;
    for(int i=0;i<vents;i++){
        double x=24+i*48./vents,w=(size>32?27.:24.)/vents;
        plate(R(x,97,w,13),w/2,0x77776f,0xfffaee);
        plate(R(x,96,w,13),w/2,0x121413,0x393b37);
    }
    plate(R(79,95,26,17),4,0xfff9ea,0xfff9ea);
    plate(R(79,94,26,17),4,0x262220,0x2f261e);
    plate(R(80.5,95.5,23,14),3,0xfdac6d,0x942e0f);
    plate(R(81,96.5,22,10),2,0xff8c45,0xff5a19);
    [NSGraphicsContext restoreGraphicsState];
    CGImageRef image=CGBitmapContextCreateImage(c);
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithCGImage:image];
    CGImageRelease(image);
    CGContextRelease(c);
    return [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
}

int main(int argc,const char *argv[]) {
    if(argc!=2) return 2;
    for(int n=16;n<=512;n*=2){
        if(n==64) continue;
        for(int scale=1;scale<=2;scale++) @autoreleasepool {
            NSString *name=[NSString stringWithFormat:@"%s/icon_%dx%d%@.png",argv[1],n,n,scale==2?@"@2x":@""];
            if(![icon(n*scale) writeToFile:name atomically:YES]) return 1;
        }
    }
    return 0;
}
