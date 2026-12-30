#import <Cocoa/Cocoa.h>

#define R CGRectMake
enum { screen=0x101117, white=0xf4f4f5, grille=0xa7a9be, blue=0x67adff, mint=0x27e6ad, coral=0xff586a };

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
    const double left=33,width=22,third=left+2*width;
    CGContextSetLineWidth(c,size>128?1.8:2);
    for(int i=0;i<3;i++) panel(c,R(left+width*i,31,width,46));
    [paint(grille) setStroke];
    for(int i=0;i<3;i++){
        double x=left+width*i;
        trace(c,x+5,35,x+width-5,35);
        trace(c,x+5,41,x+width-5,41);
    }
    trace(c,third+6,65,third+width-6,65);
    trace(c,third+6,71,third+width-6,71);
    [paint(white) setStroke];
    trace(c,third+6,50,third+6,57);
    panel(c,R(left-4,45,2*width+4,16));
    panel(c,R(left-6,61,2*width+8,8));
    for(int i=0;i<4;i++)for(int j=0;j<2;j++){
        [paint((i+j*2)%4==1?0x32685d:mint) setFill];
        CGContextFillRect(c,R(left+1+i*6,48+j*6,4,4));
    }
    [paint(blue) setFill];
    dot(c,third-14,53,3.4);
    [paint(coral) setFill];
    dot(c,third-5.5,53,3.4);
    if(size>=128){
        [paint(screen) setStroke];
        CGContextSetLineWidth(c,1.1);
        trace(c,third-14,53,third-16.4,50.6);
        trace(c,third-5.5,53,third-3.8,50.0);
        [paint(white) setStroke];
    }
    [paint(white) setFill];
    CGContextSetLineWidth(c,size>128?1.6:2);
    if(size==64)trace(c,left,65,third-5,65);
    else{
        for(int i=0;i<5;i++) CGContextFillRect(c,R(left+i*5,64,3,2));
        trace(c,third-14,65,third-5,65);
    }
}

static void smallMainframe(CGContextRef c,int size) {
    CGContextScaleCTM(c,128./size,128./size);
    CGContextSetLineWidth(c,1);
    if(size==16){
        panel(c,R(4.5,4.5,7,4));
        trace(c,6.5,4.5,6.5,6.5);
        trace(c,9.5,4.5,9.5,8.5);
        panel(c,R(3.5,6.5,6,2));
        [paint(mint) setFill];
        CGContextFillRect(c,R(4,7,1,1));
        [paint(blue) setFill];
        CGContextFillRect(c,R(6,7,1,1));
        [paint(coral) setFill];
        CGContextFillRect(c,R(8,7,1,1));
        return;
    }
    for(int i=0;i<3;i++) panel(c,R(8.5+5*i,8.5,5,10));
    [paint(grille) setStroke];
    for(int i=0;i<3;i++) trace(c,10.5+5*i,10.5,11.5+5*i,10.5);
    [paint(white) setStroke];
    panel(c,R(6.5,12.5,12,4));
    trace(c,6.5,16.5,19.5,16.5);
    trace(c,20.5,13.5,20.5,14.5);
    [paint(mint) setFill];
    CGContextFillRect(c,R(8,14,3,1));
    [paint(blue) setFill];
    dot(c,13,14.5,1.17);
    [paint(coral) setFill];
    dot(c,16,14.5,1.17);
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
    plate(R(16,17,96,72),14,0x151618,0x424446);
    plate(R(19,20,90,66),11,0x030407,0x101217);
    plate(R(20,22,88,63),10,0x0d0d13,0x1a1b25);
    CGContextSaveGState(c);
    [paint(white) setStroke];
    [paint(screen) setFill];
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    if(size>=64) mainframe(c,size);
    else smallMainframe(c,size);
    CGContextRestoreGState(c);
    int vents=size>32?8:size==16?3:6;
    for(int i=0;i<vents;i++){
        double x=24+i*48./vents,w=(size>32?27.:24.)/vents;
        if(size<64)plate(R(x,96,w,size==16?16:12),0,0x121413,0x393b37);
        else{
            plate(R(x,97,w,13),w/2,0x77776f,0xfffaee);
            plate(R(x,96,w,13),w/2,0x121413,0x393b37);
        }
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
