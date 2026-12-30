#pragma once

static const struct { int width,height,paper; } cabinetSize[count]={
    [mainframe]={194,223,0},
    [winchester]={111,163,0}, [scsiDrive]={111,163,0},
    [tapeUnit]={116,195,0}, [relayComputer]={116,195,0},
    [cardReader]={115,139,59}, [dotMatrix]={115,139,67}
};

typedef struct {
    CGContextRef c;
    unsigned body,off,low,mid,lit;
} CabinetInk;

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

static void cabVents(const CabinetInk *p,CGFloat x,CGFloat y,int w,int n,CGFloat pitch){
    cabStroke(p->c,p->low,.8);
    for(int i=0;i<n;i++){
        CGContextMoveToPoint(p->c,x,y+i*pitch);
        CGContextAddLineToPoint(p->c,x+w,y+i*pitch);
    }
    CGContextStrokePath(p->c);
}

static void cabLamps(const CabinetInk *p,CGFloat x,CGFloat y,int n,CGFloat pitch,unsigned state){
    for(int i=0;i<n;i++)cabBar(p->c,x+i*pitch,y,pitch*.58,2.8,(state>>i)&1?p->lit:p->off);
}

static void cabFascia(const CabinetInk *p,int w,int y,int n,float energy){
    cabFrame(p->c,11,y,w-22,16,1,p->mid,1,0);
    cabLamps(p,16,y+6.5,n,5,6u|((1u<<(int)(energy*n))-1));
    for(int i=0;i<3;i++)cabCircle(p->c,w-36+10*i,y+8,2.4,p->body,p->mid,.95);
}

static void cabProcessor(const CabinetInk *p,int w,float phase,float energy){
    CGContextRef c=p->c;
    unsigned step=(unsigned)(phase*2.5f);
    for(int i=0;i<3;i++){
        int x=8+60*i;
        cabFrame(c,x,8,57,210,0,p->mid,.9,0);
        cabVents(p,x+6,15,45,6,4);
        cabLine(c,x,40,x+57,40,p->mid,.9);
        cabFrame(c,x+6,48,45,13,1,p->mid,.9,0);
        cabLamps(p,x+10,53,8,4.7,(0x62u>>(i*2))|(step<<(i+1)));
        cabLine(c,x+49,74,x+49,89,p->lit,1.7);
        cabVents(p,x+6,196,45,4,4);
    }
    cabFrame(c,12,81,w-24,78,2,p->lit,1.5,p->body);
    cabFrame(c,17,86,w-34,64,.8,p->mid,.9,0);
    for(int r=0;r<4;r++){
        for(int i=0;i<3;i++){
            unsigned lamps=0xfac531u>>((r*3+i*2+step)%18);
            cabLamps(p,23+i*33,94+8*r,6,4.6,lamps);
        }
    }
    for(int i=0;i<3;i++){
        int x=131+i*18;
        cabCircle(c,x,103,6.5,p->body,p->lit,1.2);
        double a=i*1.05-2.4;
        cabLine(c,x,103,x+6*cos(a),103+6*sin(a),p->mid,1.5);
    }
    cabLamps(p,126,118,10,4.7,0x159u|(1u<<(int)(9*energy)));
    cabLine(c,18,127,176,127,p->mid,.9);
    for(int i=0;i<24;i++){
        CGFloat x=24+i*6.2;
        bool up=(0x4a2bef>>i)&1;
        cabLine(c,x,133,x,144,p->low,1);
        cabBar(c,x-1.15,up?133:139,2.3,4.5,up?p->lit:p->mid);
    }
    cabFrame(c,7,152,w-14,15,1,p->lit,1.4,p->body);
    cabFill(c,p->mid);
    for(int r=0;r<2;r++)for(int i=0;i<20;i++)CGContextFillRect(c,CGRectMake(18+i*5.5+r*2,156+r*4,4,2));
    cabFrame(c,137,156,34,6,.7,p->mid,.95,0);
    cabFrame(c,18,167,10,58,.5,p->mid,1,p->body);
    cabFrame(c,w-28,167,10,58,.5,p->mid,1,p->body);
    cabFrame(c,28,168,w-56,37,.5,p->mid,1.1,p->body);
    cabLine(c,28,172,w-28,172,p->low,.75);
    cabLine(c,29,201,w-29,201,p->low,.75);
}

static void cabDisk(const CabinetInk *p,int w,float phase,float energy){
    CGContextRef c=p->c;
    cabFascia(p,w,9,7,energy);
    cabFrame(c,11,31,w-22,102,2,p->mid,1,p->body);
    CGFloat x=w*.5,y=76;
    cabCircle(c,x,y,38,p->body,p->lit,1.6);
    for(int r=17;r<37;r+=4)cabCircle(c,x,y,r,0,r<34?p->low:p->mid,.8);
    for(int i=0;i<4;i++){
        double a=phase-.53+.045*i,dx=cos(a),dy=sin(a);
        for(int j=-1;j<=1;j+=2)cabLine(c,x+17*j*dx,y+17*j*dy,x+36*j*dx,y+36*j*dy,i?p->mid:p->lit,1.1);
    }
    cabCircle(c,x,y,12,p->body,p->lit,1.2);
    cabCircle(c,x,y,4,p->body,p->mid,1.2);
    for(int i=0;i<6;i++){
        double a=phase+i*M_PI/3;
        cabCircle(c,x+8*cos(a),y+8*sin(a),1,p->lit,0,0);
    }
    for(int i=0;i<4;i++)cabCircle(c,i%2?94:17,i>1?127:37,1.4,p->body,p->mid,1);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,83,114);
    CGContextRotateCTM(c,-.27*energy);
    CGPoint arm[]={{-3,6},{-41,-20},{2,-7}};
    cabStroke(c,p->lit,1.4);
    cabFill(c,p->body);
    CGContextAddLines(c,arm,3);
    CGContextClosePath(c);
    CGContextDrawPath(c,kCGPathFillStroke);
    cabLine(c,-35,-17,-41,-20,p->lit,3);
    CGContextRestoreGState(c);
    cabCircle(c,83,114,9,p->body,p->lit,1.4);
    cabCircle(c,83,114,4,p->body,p->mid,1);
    cabVents(p,14,140,w-28,4,4);
}

static void cabScsi(const CabinetInk *p,int w,float phase,float energy){
    CGContextRef c=p->c;
    cabFascia(p,w,9,7,energy);
    for(int i=0;i<3;i++){
        CGFloat y=31+35*i;
        bool seek=energy>.03f && (int)(phase*3/M_PI)%3==i;
        cabFrame(c,11,y,w-22,31,1,p->lit,1.05,0);
        cabFrame(c,15,y+4,w-30,15,1.5,p->mid,.9,0);
        cabStroke(c,p->low,.85);
        for(int j=0;j<16;j++){
            CGContextMoveToPoint(c,19+j*3,y+7);
            CGContextAddLineToPoint(c,19+j*3,y+16);
        }
        CGContextStrokePath(c);
        cabLine(c,17,y+24,59,y+24,p->low,.9);
        if(seek)cabLine(c,17,y+24,17+42*energy,y+24,p->lit,2);
        cabCircle(c,w-24,y+11.5,3.6,p->body,p->mid,1.1);
        cabLine(c,w-25,y+9.5,w-23,y+13.5,p->mid,.9);
        cabBar(c,66,y+22,5,3,seek?p->lit:p->mid);
        cabBar(c,74,y+22,5,3,p->lit);
        cabFrame(c,w-29,y+22,9,3,0,p->mid,1,0);
    }
    cabVents(p,14,140,w-28,4,4);
}

static void cabRelays(const CabinetInk *p,int w,uint32_t contacts,float energy){
    CGContextRef c=p->c;
    cabVents(p,14,13,w-28,4,4);
    cabFrame(c,11,32,w-22,126,1,p->mid,1,0);
    for(int i=0;i<16;i++){
        CGFloat x=15+(i%4)*22,y=37+(i/4)*30;
        unsigned pair=(contacts>>(2*i))&3;
        cabFrame(c,x,y,19,26,1,pair?p->lit:p->low,.8,0);
        for(int j=0;j<4;j++)cabLine(c,x+4,y+15+2*j,x+15,y+15+2*j,pair?p->mid:p->low,.9);
        cabLine(c,x+4,y+6,x+15,y+(pair?6:11),pair?p->lit:p->mid,1.1);
        cabCircle(c,x+4,y+6,1.6,pair&1?p->lit:p->mid,0,0);
        cabCircle(c,x+15,y+6,1.6,pair&2?p->lit:p->mid,0,0);
    }
    cabFascia(p,w,165,9,energy);
}

static void cabTape(const CabinetInk *p,int w,float phase,float energy){
    CGContextRef c=p->c;
    cabFascia(p,w,9,8,energy);
    cabFrame(c,11,31,w-22,125,1,p->mid,1,0);
    for(int i=0;i<2;i++){
        int x=i?80:36,s=i?-1:1;
        cabCircle(c,x,62,21,p->body,p->lit,1.4);
        cabCircle(c,x,62,17,p->body,p->mid,.9);
        for(int k=0;k<6;k++){
            double a=k*M_PI/3+i*.37-phase;
            cabCircle(c,x+11*cos(a),62+11*sin(a),3.7,p->body,p->mid,.9);
        }
        cabCircle(c,x,62,4,p->body,p->lit,1.1);
        cabLine(c,x-20*s,68,x-10*s,102,p->lit,1.1);
        cabLine(c,x-10*s,102,58-15*s,128,p->lit,1.1);
        cabCircle(c,x-6*s,99,5.5,p->body,p->mid,1);
        cabCircle(c,x-6*s,99,1.9,p->mid,0,0);
        cabFrame(c,x-6*s-5,117,10,30,3,p->mid,1,0);
        cabLine(c,x-6*s,120,x-6*s,132+s*8*sin(phase),p->low,1);
    }
    cabLine(c,43,128,73,128,p->lit,1.1);
    cabFrame(c,46,102,24,21,2,p->mid,1,0);
    cabFrame(c,50,106,16,13,1,p->low,1,0);
    cabCircle(c,46,124,5,p->body,p->lit,.9);
    cabCircle(c,70,124,5,p->body,p->lit,.9);
    cabFrame(c,48,130,20,8,1.5,p->mid,1.2,0);
    cabVents(p,14,166,w-28,5,4);
}

static void cabReader(const CabinetInk *p,int w,float position,float energy){
    CGContextRef c=p->c;
    cabFrame(c,10,-3,w-20,9,1,p->lit,1,p->body);
    CGContextSaveGState(c);
    CGContextClipToRect(c,CGRectMake(12,-59,w-24,63));
    for(int i=5;i>=0;i--){
        CGFloat x=20-i*.9,y=i?-43-i*3:-43+48*position;
        cabFrame(c,x,y,78,45,1.5,p->lit,1,p->body);
        if(i>1 || (i==1 && !position))continue;
        cabFill(c,p->mid);
        for(int r=0;r<7;r++)for(int col=0;col<16;col++){
            if(((0x651c>>col)^(0x159a>>((col+3*r)%16)))&1)
                CGContextFillRect(c,CGRectMake(x+5+col*4.4,y+7+r*4.55,1.9,2.9));
        }
    }
    CGContextRestoreGState(c);
    cabFrame(c,11,10,w-22,32,1,p->mid,1,p->body);
    double angle=4*M_PI*position;
    for(int i=0;i<5;i++){
        int x=24+i*17;
        cabCircle(c,x,25,6,p->body,p->mid,1);
        cabCircle(c,x,25,2,p->mid,0,0);
        cabLine(c,x,25,x+5*cos(angle),25+5*sin(angle),p->mid,1);
    }
    cabLine(c,16,32,99,32,p->lit,1.1);
    cabFascia(p,w,48,9,energy);
    cabFrame(c,11,70,w-22,37,1,p->mid,1,0);
    for(int i=0;i<6;i++)cabLine(c,19,92+i*2,96,92+i*2,p->mid,.9);
    cabFrame(c,17,75,81,5,.8,p->mid,1,0);
    if(position>.6f && position<1)cabLine(c,19,80+(position-.6)*30,96,80+(position-.6)*30,p->lit,1.5);
    cabVents(p,14,115,w-28,4,4);
}

static void cabPrinter(const CabinetInk *p,int w,float position,float energy){
    CGContextRef c=p->c;
    cabFrame(c,12,-2,w-24,9,1.5,p->lit,1,p->body);
    cabFrame(c,21,-66,73,70,.6,p->lit,1.25,p->body);
    for(int j=0;j<10;j++)for(int i=0;i<2;i++)cabCircle(c,i?89:26,-61+6.5*j,1.2,p->mid,0,0);
    int lengths[]={23,43,36,0,48,31,36,21};
    for(int j=0;j<8;j++){
        CGFloat y=-58+j*6.3;
        if(lengths[j])cabLine(c,33,y,33+lengths[j],y,p->mid,j?.95:1.75);
        else for(int i=0;i<13;i++)cabLine(c,32+i*4,y,34+i*4,y,p->low,.9);
    }
    if(position>0)cabLine(c,33,-7,33+49*position,-7,p->lit,1);
    cabFrame(c,10,4,w-20,38,2,p->mid,1,p->body);
    cabLine(c,16,13,99,13,p->low,.9);
    cabLine(c,16,28,99,28,p->mid,1);
    cabLine(c,16,31,99,31,p->mid,.9);
    CGFloat head=16+66*position;
    cabFrame(c,head,10,17,25,.5,p->lit,1.3,p->body);
    cabVents(p,head+3,16,11,3,3);
    cabFrame(c,15,52,34,8,1,p->mid,.9,0);
    for(int i=0;i<4;i++){
        if(i==3 || i<3*energy)cabBar(c,63+i*9,53,6,6,p->lit);
        else cabFrame(c,63+i*9,53,6,6,.5,p->mid,.8,0);
    }
    cabFrame(c,11,70,w-22,63,1,p->mid,.9,0);
    cabVents(p,18,79,w-36,3,4);
    cabLine(c,17,120,w-17,120,p->mid,.9);
    cabLine(c,17,124,w-17,124,p->mid,.9);
}

static void drawCabinet(CGContextRef c,int model,float phase,float energy,uint32_t contacts,CGFloat light){
    CabinetInk p={
        .c=c,
        .body=cabinetTone(amber?0x241608:0x09201a,amber?0x322109:0x0b3024,light),
        .off=cabinetTone(amber?0x5e4017:0x1c503f,amber?0x754b1a:0x215d45,light),
        .low=cabinetTone(amber?0x996126:0x31745a,amber?0xc87526:0x429967,light),
        .mid=cabinetTone(amber?0xc7802e:0x4da17c,amber?0xffb53f:0x6bde9b,light),
        .lit=cabinetTone(amber?0xfac25c:0x77d6a1,phosphor.bright,light)
    };
    int w=cabinetSize[model].width,h=cabinetSize[model].height;
    energy=fminf(1,fmaxf(0,energy));
    CGContextSaveGState(c);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    cabFrame(c,2,.625,w-4,h-.125,2,p.mid,1.15,p.body);
    cabLine(c,3,1,w-3,1,p.lit,1);
    cabLine(c,7,8,7,h-5,p.low,.7);
    cabLine(c,w-7,8,w-7,h-5,p.low,.7);
    cabLine(c,7,h-5,w-7,h-5,p.low,.7);
    cabBar(c,10,h,9,5,p.low);
    cabBar(c,w-19,h,9,5,p.low);
    switch(model){
        case mainframe: cabProcessor(&p,w,phase,energy); break;
        case winchester: cabDisk(&p,w,phase,energy); break;
        case scsiDrive: cabScsi(&p,w,phase,energy); break;
        case dotMatrix: cabPrinter(&p,w,phase,energy); break;
        case tapeUnit: cabTape(&p,w,phase,energy); break;
        case cardReader: cabReader(&p,w,phase,energy); break;
        case relayComputer: cabRelays(&p,w,contacts,energy); break;
    }
    CGContextRestoreGState(c);
}
