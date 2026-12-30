#pragma once

static void keyStroke(CGContextRef c,CGFloat x,CGFloat y,CGFloat u,CGFloat v){
    CGContextMoveToPoint(c,x,y);
    CGContextAddLineToPoint(c,u,v);
}

static void keySymbol(int model,NSPoint center,unsigned rgb){
    CGContextRef c=NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,center.x,center.y);
    CGContextScaleCTM(c,.875,.875);
    CGContextTranslateCTM(c,-16,-16);
    CGContextSetStrokeColorWithColor(c,color(rgb).CGColor);
    CGContextSetLineWidth(c,1.65);
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    switch(model){
        case mainframe:
            CGContextAddRect(c,R(4,6,24,17));
            keyStroke(c,12,27,20,27);
            keyStroke(c,16,23,16,27);
            CGContextAddLines(c,(CGPoint[]){{9,11},{13,15},{9,19}},3);
            keyStroke(c,16,18,22,18);
            break;
        case winchester:
            CGContextAddEllipseInRect(c,R(4,4,24,24));
            CGContextAddEllipseInRect(c,R(12.5,12.5,7,7));
            keyStroke(c,6,12,11,14);
            keyStroke(c,21,18,26,20);
            break;
        case scsiDrive:
            for(int y=5;y<=18;y+=13){
                CGContextAddRect(c,R(5,y,22,9));
                keyStroke(c,9,y+4.5,15,y+4.5);
                keyStroke(c,22,y+4.5,23,y+4.5);
            }
            break;
        case dotMatrix:
            CGContextAddLines(c,(CGPoint[]){{9,11},{9,4},{23,4},{23,11}},4);
            CGContextAddLines(c,(CGPoint[]){{9,22},{4,22},{4,11},{28,11},{28,22},{23,22}},6);
            CGContextAddRect(c,R(9,18,14,10));
            keyStroke(c,12,22,20,22);
            keyStroke(c,12,25,17,25);
            keyStroke(c,23,14,24,14);
            break;
        case tapeUnit:
            for(int x=3;x<=18;x+=15){
                CGContextAddEllipseInRect(c,R(x,6.5,11,11));
                keyStroke(c,x+5,12,x+6,12);
            }
            CGContextAddLines(c,(CGPoint[]){{3.4,14},{9,25},{23,25},{28.6,14}},4);
            CGContextAddRect(c,R(15,22,2,3));
            break;
        case cardReader:
            CGContextAddLines(c,(CGPoint[]){{4,11},{8,6},{28,6},{28,26},{4,26}},5);
            CGContextClosePath(c);
            for(int x=9;x<=24;x+=5){
                if(x!=14)keyStroke(c,x,11,x,14);
                if(x!=19)keyStroke(c,x,18,x,21);
            }
            break;
        case relayComputer:
            keyStroke(c,2,20,6,20);
            keyStroke(c,11,20,23,9);
            keyStroke(c,26,20,30,20);
            CGContextAddEllipseInRect(c,R(6,17.5,5,5));
            CGContextAddEllipseInRect(c,R(21,17.5,5,5));
            break;
    }
    CGContextStrokePath(c);
    CGContextRestoreGState(c);
}

static NSPoint unitKeyLamp(NSRect r){
    return P(NSMaxX(r)-17,NSMinY(r)+17);
}

static void drawUnitKey(NSRect r,int row,BOOL dark,BOOL enabled,BOOL working,BOOL selected){
    int model=slotModel[row];
    unsigned text=dark?0xf1eee3:ink;
    key(r,enabled,NO,dark);
    NSPoint center=P(NSMidX(r),NSMinY(r)+30);
    NSRect cap=R(center.x-19,center.y-19,38,38);
    if(selected){
        box(NSInsetRect(cap,-3,-3),22,0x252829);
        box(NSInsetRect(cap,-2,-2),21,phosphor.accent[1]);
    }else if(enabled){
        box(NSInsetRect(cap,-1,-1),20,dark?0x939895:0xf4f1e7);
    }else{
        CGContextRef c=NSGraphicsContext.currentContext.CGContext;
        CGContextSaveGState(c);
        CGContextSetShadowWithColor(c,CGSizeMake(1,-1),4,[NSColor.blackColor colorWithAlphaComponent:.35].CGColor);
        box(NSOffsetRect(cap,0,1),19,dark?0x343737:0xb9b6ae);
        CGContextRestoreGState(c);
    }
    if(enabled)gradient(cap,19,0x393d40,0x17191b);
    else gradient(cap,19,dark?0x727778:0xfffef8,dark?0x55595a:0xe8e5d9);
    keySymbol(model,center,enabled?0xf9f9f6:text);
    NSPoint lamp=unitKeyLamp(r);
    box(R(lamp.x-5,lamp.y-5,10,10),5,0x151717);
    box(R(lamp.x-3.5,lamp.y-3.5,7,7),3.5,!enabled?0x222522:working?0x69ff9f:0xff6927);
    keyTitle(unitNumber(row),P(NSMinX(r)+19,lamp.y),textStyle(11,dark?0xb8bcb6:0x605e58,1,.3),0);
    keyTitle(titles[model],P(center.x,NSMaxY(r)-19),textStyle(15,text,0,-.3),0);
}
