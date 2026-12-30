#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

static bool amber;
static const struct {
    unsigned bright, text, muted, glow, outline, mutedOutline, wire, mutedWire;
    unsigned top, bottom, grid, rule, field, meter;
    CGFloat pen[3][3], fill[3];
} phosphors[] = {
    {
        .bright=0x9affc4, .text=0x68c995, .muted=0x558772, .glow=0x46f9a2,
        .outline=0x3f926d, .mutedOutline=0x325844, .wire=0x357e60, .mutedWire=0x204537,
        .top=0x081d18, .bottom=0x103126, .grid=0x193b30, .rule=0x37674e,
        .field=0x0c251d, .meter=0x284639,
        .pen={{.13,.38,.28},{.224,.584,.42},{.53,1,.74}}, .fill={.043,.129,.106}
    },
    {
        .bright=0xffda82, .text=0xf6ad46, .muted=0x9d784b, .glow=0xff980d,
        .outline=0xb47329, .mutedOutline=0x67481f, .wire=0xa56725, .mutedWire=0x513716,
        .top=0x1e1308, .bottom=0x35220c, .grid=0x412e16, .rule=0x845923,
        .field=0x291a09, .meter=0x553914,
        .pen={{.46,.284,.09},{.74,.455,.13},{1,.785,.369}}, .fill={.144,.086,.029}
    }
};
#define phosphor (phosphors[amber])

typedef struct {
    double x, y, a, b, d, e;
} ArtView;

static void artPen(CGContextRef c, int light) {
    const CGFloat *pen=phosphor.pen[light];
    CGContextSetRGBStrokeColor(c,pen[0],pen[1],pen[2],1);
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

static void artCard(CGContextRef c,ArtView v,double x,double z,int light) {
    artFace(c,v,x,8,z,0);
    CGPoint corners[]={{0,6},{6,0},{73,0},{73,36},{0,36}};
    artPen(c,light);
    CGContextAddLines(c,corners,5);
    CGContextClosePath(c);
    CGContextDrawPath(c,kCGPathFillStroke);
    artLine(c,7,5,67,5,1);
    for(int i=0;i<23;i++){
        int a=4+i*3,y=9+5*((i*i+7*i/3)%5);
        artLine(c,a,y,a,y+2.5,light);
        if(i%4==1) artLine(c,a,9,a,11.5,1);
    }
    CGContextRestoreGState(c);
}

static void artReader(CGContextRef c,float position,float energy) {
    ArtView v={45,55,.965,.19,-.56,.59};
    artBox(c,v,4,4,36,172,61,5);
    artBox(c,v,0,0,0,180,69,37);
    artFace(c,v,180,0,0,2);
    artRect(c,4,4,61,29,1);
    for(int i=8;i<31;i+=4) artLine(c,10,i,43,i,1);
    artCircle(c,55,18,6,2);
    artLine(c,52,21,58,15,1);
    CGContextRestoreGState(c);
    artFace(c,v,0,69,0,1);
    artRect(c,4,4,172,29,1);
    artRect(c,9,9,38,8,2);
    for(int i=0;i<5;i++) artRect(c,9+8*i,21,6,7,i?1:2);
    for(int i=0;i<12;i++) artLine(c,57+3*i,10,57+3*i,28,1);
    artRect(c,101,8,68,21,1);
    artLine(c,125,13,143,13,2);
    CGContextRestoreGState(c);
    artFace(c,v,0,0,0,0);
    artRect(c,3,5,174,43,1);
    for(int i=0;i<5;i++) artRect(c,6+9*i,53,7,10,i<1+energy*4?2:1);
    for(int i=0;i<8;i++) artLine(c,133+5*i,54,133+5*i,62,1);
    CGContextRestoreGState(c);
    artBox(c,v,1,4,-53,3,42,53);
    artBox(c,v,104,8,-8,73,36,8);
    artCard(c,v,104,-8,1);
    artFace(c,v,104,44,-8,1);
    for(int i=2;i<8;i+=2) artLine(c,0,i,72,i,1);
    CGContextRestoreGState(c);
    if(position>.1f && position<1){
        double settle=fmax(0,5*position-4);
        double lead=fmin(1,(position-.1)/.7);
        artCard(c,v,4+100*lead-2*sin(M_PI*settle),-15+7*settle,2);
    }
    artBox(c,v,177,4,-21,3,42,21);
    artFace(c,v,4,44,-14,1);
    artRect(c,0,0,73,14,1);
    artLine(c,2,7,71,7,1);
    for(int i=0;i<3;i++){
        int x=21+i*15;
        artCircle(c,x,7,5,1);
        artLine(c,x,7,x+4*cos(6*M_PI*position),7+4*sin(6*M_PI*position),2);
    }
    CGContextRestoreGState(c);
    artBox(c,v,4,8,-49,73,36,35);
    artCard(c,v,4,-49,2);
    artFace(c,v,4,44,-49,1);
    for(int i=2;i<35;i+=3) artLine(c,0,i,72,i,1);
    CGContextRestoreGState(c);
    for(int i=0;i<2;i++) artBox(c,v,9+i*55,45,-53,7,3,53);
    artBox(c,v,79,1,-32,23,50,32);
    artFace(c,v,79,51,-32,1);
    artRect(c,4,4,15,5,energy>.25f?2:1);
    artCircle(c,11.5,20,8,2);
    artCircle(c,11.5,20,5,1);
    artLine(c,11.5,20,11.5+5*cos(4*M_PI*position),20+5*sin(4*M_PI*position),2);
    CGContextRestoreGState(c);
    artFace(c,v,102,1,-32,2);
    artRect(c,4,15,42,13,2);
    for(int i=4;i<10;i+=3) artLine(c,6,i,43,i,1);
    CGContextRestoreGState(c);
}

static void artRelays(CGContextRef c,uint32_t contacts,float energy) {
    ArtView v={43,8,.985,.155,-.69,.43};
    for(int i=0;i<2;i++) artBox(c,v,6+132*i,4,108,22,36,10);
    artBox(c,v,0,0,0,166,44,109);
    artFace(c,v,0,0,0,0);
    for(int i=0;i<3;i++) {
        int a=5+i*53;
        artRect(c,a,5,49,34,1);
        for(int k=10;k<35;k+=5) artLine(c,a+7,k,a+42,k,1);
    }
    CGContextRestoreGState(c);
    artFace(c,v,166,0,0,2);
    artRect(c,4,5,36,99,1);
    for(int i=0;i<4;i++){
        artPen(c,1);
        CGContextMoveToPoint(c,36,16+i*3);
        CGContextAddCurveToPoint(c,8+i*3,16+i*3,6+i*3,86,36,80-i*3);
        CGContextStrokePath(c);
    }
    artRect(c,8,85,28,13,1);
    for(int i=0;i<6;i++) artLine(c,11+4*i,89,11+4*i,94,1);
    CGContextRestoreGState(c);
    artFace(c,v,0,44,0,1);
    artRect(c,5,4,156,10,1);
    for(int i=0;i<32;i++){
        double x=9+4.5*i+2*(i/8);
        int on=(contacts>>i)&1;
        artRect(c,x,7,2.5,4,on?2:1);
        if(on) artLine(c,x+1.25,8,x+1.25,10,2);
    }
    for(int j=0;j<2;j++) {
        int y=18+j*35;
        artRect(c,5,y,156,32,1);
        for(int i=0;i<8;i++){
            int x=9+i*19;
            unsigned bits=(contacts>>(j*16+i*2))&3;
            int light=bits?2:1;
            artLine(c,x+4,y+3,x+4,y+28,1);
            artRect(c,x,y+9,8,14,light);
            artRect(c,x-1,y+7,10,2,light);
            artRect(c,x-1,y+23,10,2,light);
            for(int k=11;k<23;k+=3) artLine(c,x,y+k,x+8,y+k+1,light);
            for(int k=0;k<2;k++){
                int active=(bits>>k)&1;
                int a=x+12+3*k;
                artLine(c,x+4,y+3+k*2,a,y+3+k*2,1);
                artLine(c,a,y+3+k*2,a,y+10+k*3,1);
                artLine(c,a,y+27,a+(active?0:-2),y+10+k*3,active?2:1);
            }
            artLine(c,x-1,y+28,x+15,y+28,2);
        }
    }
    artRect(c,5,89,156,15,1);
    for(int i=0;i<10;i++) {
        int a=13+i*8;
        artCircle(c,a,99,1.8,1);
        artLine(c,a,99,a+1,93,2);
    }
    for(int i=0;i<3;i++) artRect(c,99+11*i,94,8,5,i<energy*3?2:1);
    artCircle(c,145,96.5,5,2);
    artLine(c,145,96.5,148,93,1);
    CGContextRestoreGState(c);
}

static void drawMachine(CGContextRef c,int model,float phase,float energy,uint32_t contacts) {
    CGContextSaveGState(c);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    CGContextSetLineCap(c,kCGLineCapRound);
    const CGFloat *fill=phosphor.fill;
    CGContextSetRGBFillColor(c,fill[0],fill[1],fill[2],1);
    if(model<2) artDisk(c,model,phase,energy);
    else if(model<4) artCabinet(c,model,phase,energy);
    else if(model==4) artPrinter(c,phase,energy);
    else if(model==5) artReader(c,phase,energy);
    else artRelays(c,contacts,energy);
    CGContextRestoreGState(c);
}
