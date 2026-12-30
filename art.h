#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

static const struct {
    unsigned bright, text, glow, outline, mutedOutline, wire, mutedWire;
    unsigned field, meter, accent[4];
} phosphor = {
    .bright=0xf4f4f5, .text=0xb7b7c8, .glow=0x27e6ad,
    .outline=0x9292a8, .mutedOutline=0x50505d, .wire=0x57576e, .mutedWire=0x353544,
    .field=0x0d0d13, .meter=0x363645,
    .accent={0x67adff,0x27e6ad,0xf5f5f4,0xff586a}
};

static unsigned cabinetTone(unsigned idle,unsigned live,CGFloat light){
    unsigned result=0;
    for(int i=0;i<=16;i+=8){
        CGFloat a=(idle>>i)&255,b=(live>>i)&255;
        result|=(unsigned)(a+(b-a)*light+.5)<<i;
    }
    return result;
}

static void cabStroke(CGContextRef c,unsigned rgb,CGFloat width){
    CGContextSetRGBStrokeColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1);
    CGContextSetLineWidth(c,width);
}

static void cabFill(CGContextRef c,unsigned rgb){
    CGContextSetRGBFillColor(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1);
}

static void cabBar(CGContextRef c,CGFloat x,CGFloat y,CGFloat w,CGFloat h,unsigned rgb){
    cabFill(c,rgb);
    CGContextFillRect(c,CGRectMake(x,y,w,h));
}

static void cabLine(CGContextRef c,CGFloat x,CGFloat y,CGFloat x2,CGFloat y2,unsigned rgb,CGFloat width){
    cabStroke(c,rgb,width);
    CGContextMoveToPoint(c,x,y);
    CGContextAddLineToPoint(c,x2,y2);
    CGContextStrokePath(c);
}

static void cabFrame(CGContextRef c,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat radius,
                     unsigned rgb,CGFloat width,unsigned fill){
    CGRect rect=CGRectMake(x,y,w,h);
    if(radius>0){
        CGPathRef path=CGPathCreateWithRoundedRect(rect,radius,radius,NULL);
        CGContextAddPath(c,path);
        CGPathRelease(path);
    }else CGContextAddRect(c,rect);
    cabStroke(c,rgb,width);
    if(fill)cabFill(c,fill);
    CGContextDrawPath(c,fill?kCGPathFillStroke:kCGPathStroke);
}

static void cabCircle(CGContextRef c,CGFloat x,CGFloat y,CGFloat r,unsigned fill,unsigned stroke,CGFloat width){
    CGRect rect=CGRectMake(x-r,y-r,2*r,2*r);
    if(fill){
        cabFill(c,fill);
        CGContextFillEllipseInRect(c,rect);
    }
    if(stroke){
        cabStroke(c,stroke,width);
        CGContextStrokeEllipseInRect(c,rect);
    }
}
