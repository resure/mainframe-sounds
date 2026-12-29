#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <math.h>

typedef struct {
    double x, y, a, b, d, e;
} ArtView;

static void artPen(CGContextRef c, int light) {
    static const CGFloat colors[][4] = {
        { .13,.38,.28,1 }, { .224,.584,.42,1 }, { .53,1,.74,1 }
    };
    CGContextSetRGBStrokeColor(c, colors[light][0],colors[light][1],colors[light][2],1);
    CGContextSetLineWidth(c, light == 2 ? 1.25 : .95);
}

static void artRect(CGContextRef c,double x,double y,double w,double h,int light) {
    CGRect r=CGRectMake(x,y,w,h);
    CGContextFillRect(c,r);
    artPen(c,light);
    CGContextStrokeRect(c,r);
}

static void artCircle(CGContextRef c,double x,double y,double r,int light) {
    CGRect box=CGRectMake(x-r,y-r,r*2,r*2);
    CGContextFillEllipseInRect(c,box);
    artPen(c,light);
    CGContextStrokeEllipseInRect(c,box);
}

static void artLine(CGContextRef c,double x,double y,double u,double v,int light) {
    artPen(c,light);
    CGContextMoveToPoint(c,x,y);
    CGContextAddLineToPoint(c,u,v);
    CGContextStrokePath(c);
}

static void artFace(CGContextRef c,ArtView v,double x,double y,double z,int face) {
    CGContextSaveGState(c);
    CGContextConcatCTM(c,CGAffineTransformMake(
        face==2 ? v.d:v.a,face==2 ? v.e:v.b,face ? 0:v.d,face ? 1:v.e,
        v.x+x*v.a+y*v.d,v.y+x*v.b+y*v.e+z));
}

static void artBox(CGContextRef c,ArtView v,double x,double y,double z,double w,double d,double h) {
    artFace(c,v,x+w,y,z,2);
    artRect(c,0,0,d,h,1);
    CGContextRestoreGState(c);
    artFace(c,v,x,y+d,z,1);
    artRect(c,0,0,w,h,2);
    CGContextRestoreGState(c);
    artFace(c,v,x,y,z,0);
    artRect(c,0,0,w,d,2);
    CGContextRestoreGState(c);
}

static void artDisk(CGContextRef c,int model,float phase,float energy) {
    ArtView v={93,10,.91,.387,-.78,.535};
    double w=134,d=108,h=model ? 23:37;
    if(model) v.y+=7;
    artBox(c,v,3,3,h-2,w-6,d-6,5);
    artBox(c,v,0,0,0,w,d,h);
    artFace(c,v,w,0,0,2);
    for(int i=4;i<h-1;i+=4) artLine(c,1,i,d-1,i,1);
    for(int i=0;i<2;i++) {
        artRect(c,10+i*76,0,12,h,2);
        artCircle(c,16+i*76,h*.55,3,2);
    }
    CGContextRestoreGState(c);
    artFace(c,v,0,d,0,1);
    artRect(c,3,3,w-6,h-6,1);
    if(model) {
        artRect(c,8,6,83,11,2);
        for(int i=11;i<90;i+=3)
            for(int j=10;j<=13;j+=3) artLine(c,i,j,i+.7,j,2);
        artRect(c,98,6,27,11,2);
        for(int i=102;i<125;i+=6) artCircle(c,i,11.5,1.35,2);
    } else {
        for(int i=8;i<=22;i+=4) artLine(c,8,i,126,i,1);
        artRect(c,8,26,16,4,2);
        artLine(c,10,28,10+12*energy,28,2);
        for(int i=87;i<128;i+=3) artLine(c,i,26,i,30,1);
    }
    CGContextRestoreGState(c);
    artFace(c,v,0,0,0,0);
    artRect(c,3,3,w-6,d-6,1);
    for(int i=0;i<6;i++) {
        int x=7+60*(i%3), y=7+94*(i/3);
        artCircle(c,x,y,2.3,2);
        artLine(c,x-1,y+1,x+1,y-1,1);
    }
    if(model) {
        CGContextTranslateCTM(c,w,d);
        CGContextRotateCTM(c,M_PI);
    }
    for(int i=0;i<8;i++) artLine(c,96+i*4,10,98+i*4,25,0);
    for(int i=0;i<3;i++) artCircle(c,108+i*7,33,2,1);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,52,54);
    for(int i=6;i>0;i-=2) artCircle(c,0,i,45,1);
    artCircle(c,0,0,45,2);
    artCircle(c,0,0,42.5,1);
    for(int i=38;i>17;i-=5) artCircle(c,0,0,i,0);
    CGContextRotateCTM(c,phase);
    for(int j=0;j<2;j++){
        for(int i=0;i<6;i++) {
            CGContextRotateCTM(c,.043);
            artLine(c,19,0,41,0,i==3?2:1);
        }
        CGContextRotateCTM(c,M_PI-.258);
    }
    artCircle(c,0,0,16,2);
    artCircle(c,0,0,13,1);
    for(int i=0;i<6;i++){
        CGContextRotateCTM(c,M_PI/3);
        artCircle(c,10,0,1.45,2);
    }
    artCircle(c,0,0,5,2);
    artCircle(c,0,0,2,1);
    CGContextRestoreGState(c);
    CGContextTranslateCTM(c,111,75);
    artRect(c,-14,-22,29,43,1);
    artRect(c,-10,-18,21,36,1);
    CGContextRotateCTM(c,-.31+.325*energy);
    CGPoint arm[]={{-54,-2},{-2,-8},{11,-13},{11,13},{-2,8},{-54,2}};
    artPen(c,2);
    CGContextAddLines(c,arm,6);
    CGContextClosePath(c);
    CGContextDrawPath(c,kCGPathFillStroke);
    artLine(c,-44,0,-12,-3,1);
    artLine(c,-44,0,-12,3,1);
    artRect(c,-60,-1,7,2,2);
    artCircle(c,0,0,8,2);
    artCircle(c,0,0,5,1);
    artCircle(c,0,0,2,2);
    CGContextRestoreGState(c);
}

static void artCabinet(CGContextRef c,int model,float phase,float energy) {
    ArtView v={57,5,.98,.125,-.74,.386};
    int tape=model==3;
    double w=tape?119:166,d=tape?51:62,h=tape?126:113;
    if(tape) v.x+=18;
    else {
        v.x+=8;
        v.y+=7;
        CGContextTranslateCTM(c,9,7);
        CGContextScaleCTM(c,.92,.92);
    }
    artBox(c,v,4,4,h-1,w-8,d-8,6);
    artBox(c,v,0,0,0,w,d,h);
    artFace(c,v,0,0,0,0);
    for(int i=7;i<d-5;i+=4) artLine(c,9,i,w-9,i,0);
    CGContextRestoreGState(c);
    artFace(c,v,w,0,0,2);
    artRect(c,4,4,d-8,h-8,1);
    for(int i=10;i<35;i+=3) artLine(c,9,i,d-9,i,1);
    for(int i=0;i<9;i++) artLine(c,9,h-10-3*i,d-9,h-10-3*i,1);
    CGContextRestoreGState(c);
    artFace(c,v,0,d,0,1);
    if(tape) {
        artRect(c,4,4,111,13,1);
        for(int i=0;i<6;i++) artRect(c,7+i*7,8,4,5,i<2+energy*4?2:1);
        artRect(c,87,8,24,5,1);
        artRect(c,4,20,111,101,2);
        artRect(c,10,73,99,43,1);
        artRect(c,44,80,31,16,2);
        for(int i=0;i<2;i++) {
            int x=32+i*55;
            artLine(c,x-16,52,x-10,104,2);
            artLine(c,x+16,52,x+10,104,2);
            artCircle(c,x,104,10,2);
            artCircle(c,x,104,7,1);
            artCircle(c,x,81,5,2);
            artCircle(c,x,81,2,1);
            artCircle(c,x,48,25,2);
            artCircle(c,x,48,22,1);
            artCircle(c,x,48,17+(i?1:-1)*4*sin(phase),1);
            CGContextSaveGState(c);
            CGContextTranslateCTM(c,x,48);
            CGContextRotateCTM(c,phase*3);
            for(int j=0;j<6;j++){
                CGContextRotateCTM(c,M_PI/3);
                artCircle(c,14,0,4.8,2);
            }
            artCircle(c,0,0,6,2);
            artCircle(c,0,0,3,1);
            CGContextRestoreGState(c);
        }
        artLine(c,37,83,82,83,2);
    } else {
        for(int i=0;i<3;i++) {
            int x=3+55*i;
            artRect(c,x,3,50,107,1);
            for(int j=9;j<25;j+=3) artLine(c,x+4,j,x+46,j,1);
            artRect(c,x+3,29,44,13,2);
            for(int j=0;j<7;j++) artLine(c,x+7+5*j,34,x+7+5*j,37,j==i?2:1);
            artLine(c,x+43,50,x+43,64,2);
            for(int j=94;j<107;j+=3) artLine(c,x+4,j,x+46,j,1);
        }
    }
    CGContextRestoreGState(c);
    if(tape) return;
    artBox(c,v,21,72,83,83,24,31);
    artBox(c,v,9,67,79,107,37,5);
    artBox(c,v,12,65,40,101,11,39);
    artFace(c,v,12,76,40,1);
    artRect(c,3,3,95,33,1);
    for(int i=0;i<15;i++) for(int j=0;j<4;j++) {
        int x=7+4*i,y=8+j*5;
        artLine(c,x,y,x+1,y,sin(i*97+j*3+phase*11)>0?2:1);
    }
    for(int i=0;i<3;i++) artCircle(c,73+i*9,13,3,2);
    for(int i=7;i<95;i+=5) artLine(c,i,28,i,32,2);
    CGContextRestoreGState(c);
    artFace(c,v,15,81,79,0);
    for(int i=0;i<13;i++) for(int j=0;j<3;j++) artRect(c,5*i,5*j,4,4,1);
    artRect(c,69,0,24,13,2);
    CGContextRestoreGState(c);
}

static void artPrinter(CGContextRef c,float position,float energy) {
    ArtView v={74,48,.94,.265,-.76,.45};
    artBox(c,v,4,4,32,138,74,8);
    artBox(c,v,0,0,0,146,82,33);
    artFace(c,v,0,82,0,1);
    artRect(c,6,6,134,21,1);
    for(int i=10;i<26;i+=4) artLine(c,10,i,136,i,1);
    CGContextRestoreGState(c);
    artFace(c,v,146,0,0,2);
    for(int i=48;i<78;i+=3) artLine(c,i,6,i,27,1);
    artCircle(c,17,15,10,2);
    artCircle(c,17,15,7,1);
    CGContextRestoreGState(c);
    artFace(c,v,0,0,0,0);
    artRect(c,7,8,132,47,2);
    artRect(c,11,12,124,26,1);
    for(int i=0;i<5;i++) artRect(c,101+i*7,64,5,9,i==1?2:1);
    for(int i=0;i<16;i++) artLine(c,11+i*4,62,11+i*4,76,1);
    CGContextRestoreGState(c);
    artFace(c,v,19,27,-56,1);
    CGContextConcatCTM(c,CGAffineTransformMake(1,0,-.15,1,8,0));
    artRect(c,0,0,108,56,2);
    for(int i=4;i<56;i+=6) {
        artCircle(c,4,i,1.3,2);
        artCircle(c,104,i,1.3,2);
    }
    for(int i=0;i<9;i++) {
        int y=6+i*5;
        artLine(c,12,y,19,y,1);
        artLine(c,23,y,46+19*sin(i*2),y,1);
        artLine(c,71,y,96,y,1);
    }
    CGContextRestoreGState(c);
    artFace(c,v,0,0,0,0);
    artRect(c,10,30,126,5,2);
    artRect(c,10,43,126,3,1);
    CGContextRestoreGState(c);
    double head=17+88*position;
    artBox(c,v,head,34,-10,23,16,10);
    artFace(c,v,head,34,-10,0);
    for(int i=3;i<22;i+=3) artLine(c,i,2,i,14,energy>.5?2:1);
    CGContextRestoreGState(c);
}

static void drawMachine(CGContextRef c,int model,float phase,float energy) {
    CGContextSaveGState(c);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    CGContextSetLineCap(c,kCGLineCapRound);
    CGContextSetRGBFillColor(c,.043,.129,.106,1);
    if(model<2) artDisk(c,model,phase,energy);
    else if(model<4) artCabinet(c,model,phase,energy);
    else artPrinter(c,phase,energy);
    CGContextRestoreGState(c);
}
