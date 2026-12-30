#pragma once

static void cutPath(CGContextRef c,const CGPoint *points,size_t n,bool filled){
    CGContextAddLines(c,points,n);
    cabStroke(c,phosphor.bright,2.3);
    if(filled){
        CGContextClosePath(c);
        cabFill(c,phosphor.field);
    }
    CGContextDrawPath(c,filled?kCGPathFillStroke:kCGPathStroke);
}

static void cutDashes(CGContextRef c,CGFloat x,CGFloat y,CGFloat length,CGFloat height,
                      CGFloat mark,CGFloat gap,unsigned rgb){
    CGContextSetLineDash(c,0,(CGFloat[]){mark,gap},2);
    cabLine(c,x,y,x+length,y,rgb,height);
    CGContextSetLineDash(c,0,NULL,0);
}

static void cutReel(CGContextRef c,CGFloat x,CGFloat angle){
    unsigned edge=phosphor.bright;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,x,90);
    cabCircle(c,0,0,79.5,0,edge,2.9);
    cabCircle(c,0,0,26,0,edge,2.5);
    cabCircle(c,0,0,20.5,0,edge,1.6);
    cabCircle(c,0,0,5.4,phosphor.field,edge,2.5);
    CGContextRotateCTM(c,angle);
    for(int i=0;i<3;i++){
        cabLine(c,0,-73,0,-41,edge,2.5);
        cutPath(c,(CGPoint[]){{-4,-26},{-4,-30},{4,-30},{4,-26}},4,false);
        CGContextRotateCTM(c,2*M_PI/3);
    }
    CGContextRestoreGState(c);
}

static void cutTape(CGContextRef c,CGFloat phase,CGFloat activity){
    unsigned trace=phosphor.wire,edge=phosphor.bright,signal=phosphor.accent[1];
    cabCircle(c,104,90,60,0,trace,3);
    cabCircle(c,296,90,39,0,trace,3);
    cabStroke(c,trace,3);
    CGContextMoveToPoint(c,47,109);
    CGContextAddLineToPoint(c,72,190);
    CGContextAddQuadCurveToPoint(c,74,196,81,198);
    CGContextAddLineToPoint(c,136,216);
    CGContextAddLineToPoint(c,264,216);
    CGContextAddLineToPoint(c,319,198);
    CGContextAddQuadCurveToPoint(c,325,196,326,190);
    CGContextAddLineToPoint(c,334,100);
    CGContextStrokePath(c);
    cutReel(c,104,(-15+activity*240)*M_PI/180-phase);
    cutReel(c,296,(20+activity*385)*M_PI/180-phase*5/3);
    CGFloat dx=5*cos(-3*phase-.93),dy=5*sin(-3*phase-.93);
    for(int i=0;i<2;i++){
        CGFloat x=i?263:137;
        cabCircle(c,i?319:79,190,7,phosphor.field,edge,2.25);
        cabCircle(c,x,206,10.5,phosphor.field,edge,2.5);
        cabLine(c,x-dx,206-dy,x+dx,206+dy,edge,2.25);
        cabLine(c,i?209:179,227,i?221:191,227,trace,2.25);
    }
    cabFrame(c,184,191,32,25,0,edge,2.25,phosphor.field);
    cabFrame(c,194,206,12,11,0,signal,3,phosphor.field);
    cabLine(c,200,217,200,228,signal,2.25);
    cabStroke(c,phosphor.text,2.25);
    CGContextMoveToPoint(c,190,155);
    CGContextAddArc(c,207,146.5,8.5,M_PI_2,-M_PI_2,true);
    CGContextAddLineToPoint(c,194,138);
    CGContextMoveToPoint(c,199,133);
    CGContextAddLineToPoint(c,194,138);
    CGContextAddLineToPoint(c,199,143);
    CGContextStrokePath(c);
}

static void cutWinchester(CGContextRef c,CGFloat phase,CGFloat position){
    unsigned trace=phosphor.wire,dim=phosphor.text,edge=phosphor.bright;
    cabFrame(c,42,9,316,222,11,trace,2.2,0);
    for(int i=0;i<4;i++){
        int x=i%2?345:55,y=i<2?22:218;
        cabCircle(c,x,y,4,0,dim,2.2);
        cabLine(c,x-2.8,y-2.8,x+2.8,y+2.8,dim,2.2);
        cabLine(c,274,35+9*i,336,35+9*i,dim,1.6);
    }
    cabLine(c,283,81,301,81,phosphor.accent[0],4);
    cutDashes(c,309,81,26,4,9,8,phosphor.accent[0]);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,153,120);
    cabCircle(c,0,0,95,0,edge,2.7);
    for(int r=46;r<=82;r+=12)cabCircle(c,0,0,r,0,trace,1.8);
    cabCircle(c,0,0,30.5,0,edge,2.2);
    cabCircle(c,0,0,13,0,dim,2.2);
    cabCircle(c,0,0,6,0,edge,2.2);
    CGContextRotateCTM(c,phase);
    for(int i=0;i<6;i++){
        CGFloat a=i*M_PI/3;
        cabCircle(c,22.5*cos(a),22.5*sin(a),1.9,edge,0,0);
    }
    cabLine(c,0,-34,0,-91,dim,2.2);
    cabLine(c,5,-34,11,-90,dim,2.2);
    cabLine(c,10,-33,22,-88,dim,2.2);
    cabLine(c,-63,63,-29,29,trace,2.2);
    cabLine(c,-55,69,-25,32,trace,2.2);
    CGContextRestoreGState(c);
    CGContextTranslateCTM(c,282,174);
    CGContextRotateCTM(c,(43-18*position)*M_PI/180);
    CGContextAddLines(c,(CGPoint[]){{1,23},{-115,-18},{-129,-29},{-127,-36},{-102,-35},{8,-23},{42,-26}},7);
    CGContextAddQuadCurveToPoint(c,72,-9,51,24);
    CGContextClosePath(c);
    cabFill(c,phosphor.field);
    cabStroke(c,edge,2.2);
    CGContextDrawPath(c,kCGPathFillStroke);
    cabLine(c,-22,-11,-90,-24,trace,2.2);
    cabLine(c,-90,-24,-16,-19,trace,2.2);
    cabLine(c,43,-12,41,13,trace,2.2);
    cabLine(c,41,13,48,13,trace,2.2);
    cabLine(c,-135,-34,-109,-29,phosphor.accent[1],8);
    cabCircle(c,0,0,22,phosphor.field,edge,2.2);
    cabCircle(c,0,0,13,0,dim,2.2);
    cabCircle(c,0,0,4.5,0,edge,2.2);
}

static void cutPlatter(CGContextRef c,CGFloat y,CGFloat rx,CGFloat ry,CGFloat rim,unsigned edge){
    CGRect disk=CGRectMake(191-rx,y-ry,rx*2,ry*2);
    if(rim){
        cabStroke(c,edge,2.25);
        cabFill(c,phosphor.field);
        CGContextAddEllipseInRect(c,CGRectOffset(disk,0,rim));
        CGContextDrawPath(c,kCGPathFillStroke);
        cabBar(c,191-rx,y,rx*2,rim,phosphor.field);
        for(int i=-1;i<=1;i+=2)cabLine(c,191+i*rx,y,191+i*rx,y+rim,edge,2.25);
        CGContextFillEllipseInRect(c,disk);
    }
    cabStroke(c,edge,rim?2.25:1.8);
    CGContextStrokeEllipseInRect(c,disk);
}

static void cutScsi(CGContextRef c,CGFloat position){
    unsigned trace=phosphor.wire,edge=phosphor.bright;
    cutPlatter(c,163,123,52,11,phosphor.text);
    cutPlatter(c,117,123,52,11,phosphor.text);
    cutPlatter(c,71,123,52,11,edge);
    cutPlatter(c,71,107,44,0,trace);
    cutPlatter(c,71,91,36,0,trace);
    cutPlatter(c,71,74,29,0,trace);
    cutPlatter(c,61,37,15,6,edge);
    cutPlatter(c,61,15,6,0,edge);
    CGContextTranslateCTM(c,-55*position,0);
    cabFrame(c,323,71,28,132,5,edge,2.25,phosphor.field);
    for(int y=87;y<=179;y+=46){
        cabFrame(c,255,y-5,68,10,0,edge,2.25,phosphor.field);
        cabLine(c,248,y,266,y,phosphor.accent[1],7);
    }
    cabLine(c,337,80,337,175,trace,2.25);
    cabCircle(c,337,190,4,0,edge,2.25);
}

static void cutPrinter(CGContextRef c,CGFloat position){
    unsigned dim=phosphor.text,trace=phosphor.wire,signal=phosphor.accent[1];
    cutPath(c,(CGPoint[]){{82,117},{82,12},{318,12},{318,117}},4,false);
    CGContextSetLineDash(c,0,(CGFloat[]){5,6},2);
    cabLine(c,97,18,97,106,dim,4.5);
    cabLine(c,303,18,303,106,dim,4.5);
    CGContextSetLineDash(c,0,NULL,0);
    const int lines[][3]={{115,32,50},{174,32,28},{212,32,39},{115,45,94},{220,45,12},
                          {115,69,110},{236,69,46},{115,82,62},{186,82,45}};
    for(int i=0;i<9;i++)cutDashes(c,lines[i][0],lines[i][1],lines[i][2],3.5,5,3,trace);
    cutDashes(c,115,95,165*position,4,3,4,signal);
    cutPath(c,(CGPoint[]){{82,88},{57,88},{31,122},{31,211},{369,211},{369,122},{343,88},{318,88}},8,false);
    cabLine(c,31,122,369,122,phosphor.bright,2.3);
    cabLine(c,31,188,369,188,phosphor.bright,2.3);
    cabFrame(c,46,136,308,38,6,trace,2.3,0);
    cabLine(c,46,155,354,155,dim,2.3);
    cabLine(c,51,199,116,199,dim,4);
    cabLine(c,274,199,288,199,phosphor.accent[0],5);
    cutDashes(c,302,199,36,4,14,8,dim);
    for(int x=68;x<=309;x+=241)
        cutPath(c,(CGPoint[]){{x,212},{x,223},{x+23,223},{x+23,212}},4,false);
    CGContextTranslateCTM(c,115+165*position,0);
    cabFrame(c,-13,103,26,6,0,dim,2.3,phosphor.field);
    cutPath(c,(CGPoint[]){{-26,174},{-26,131},{-13,109},{13,109},{26,131},{26,174}},6,true);
    for(int y=137;y<=151;y+=7)cabLine(c,-16,y,16,y,dim,2.3);
    cabLine(c,-9,115,9,115,signal,5);
}

static void cutProcessor(CGContextRef c,CGFloat phase,CGFloat activity){
    unsigned dim=phosphor.text,trace=phosphor.wire,edge=phosphor.bright;
    cabFrame(c,61,19,278,31,0,trace,2.2,0);
    cabFrame(c,46,50,308,132,6,edge,2.2,0);
    cabLine(c,46,137,354,137,edge,2.2);
    cabLine(c,233,50,233,137,edge,2.2);
    cutPath(c,(CGPoint[]){{46,182},{20,210},{380,210},{354,182}},4,false);
    cutPath(c,(CGPoint[]){{20,210},{20,219},{380,219},{380,210}},4,false);
    cabLine(c,76,32,172,32,trace,2.2);
    cabLine(c,195,32,245,32,trace,2.2);
    cabLine(c,268,32,325,32,trace,2.2);
    int step=(int)(phase*8/M_PI+activity*12)&15;
    for(int i=0;i<4;i++){
        unsigned bits=0xc4b913b5u>>((step+4*i)%16);
        for(int j=0;j<13;j++)
            cabBar(c,66+j*12,66+i*16,5,6,(bits>>j)&1?phosphor.accent[1]:trace);
    }
    cabCircle(c,268,92,20,0,phosphor.accent[0],2.5);
    cabCircle(c,319,92,20,0,phosphor.accent[3],2.5);
    CGFloat angle=(activity*250-125)*M_PI/180;
    cabLine(c,268,92,268+16*sin(angle),92-16*cos(angle),phosphor.accent[0],2.5);
    cabLine(c,319,92,330,81,phosphor.accent[3],2.5);
    for(int i=0;i<24;i++){
        if(i==3 || i==13 || i==14 || i==20)continue;
        int x=62+12*i;
        cabBar(c,x,149,6,16,edge);
        if((0x24c411u>>i)&1)cabBar(c,x,149,6,8,phosphor.accent[0]);
    }
    cutDashes(c,63,192,190,4,9,4,dim);
    cutDashes(c,55,201,208,4,9,4,dim);
    cabFrame(c,293,192,49,10,0,dim,2.2,0);
}

static void cutCard(CGContextRef c,CGFloat position){
    unsigned dim=phosphor.text,trace=phosphor.wire,signal=phosphor.accent[1];
    cabFrame(c,22,56,357,96,0,trace,2.3,0);
    cabFrame(c,39,46,323,116,0,trace,2.3,phosphor.field);
    cutPath(c,(CGPoint[]){{53,169},{53,39},{76,16},{347,16},{347,169}},5,true);
    const unsigned holes[]={0x22633,0xb3a24,0x0890b,0x44088,0x04a22,0x52144,0x11221};
    unsigned empty=cabinetTone(phosphor.field,trace,.6);
    for(int i=0;i<7;i++)for(int j=0;j<20;j++)
        cabBar(c,73+13*j,47+14*i,4,7,(holes[i]>>j)&1?phosphor.bright:empty);
    CGFloat x=72+position*255;
    cabLine(c,x,34,x,150,signal,2.4);
    for(int i=0;i<2;i++){
        int y=i?158:26;
        CGContextAddLines(c,(CGPoint[]){{x-6,y},{x+6,y},{x,i?149:35}},3);
        cabFill(c,signal);
        CGContextFillPath(c);
    }
    cutPath(c,(CGPoint[]){{52,169},{32,193},{32,218},{368,218},{368,193},{348,169}},6,false);
    cabLine(c,32,193,368,193,phosphor.bright,2.3);
    cutDashes(c,78,181,244,4,6,6,dim);
    cutDashes(c,50,206,81,4,6,6,dim);
    cutDashes(c,155,206,87,4,6,6,dim);
    cutDashes(c,318,206,30,5,6,6,phosphor.accent[0]);
}

static void cutRelays(CGContextRef c,Motion m,CGFloat activity){
    unsigned trace=phosphor.wire,edge=phosphor.bright;
    cabFrame(c,20,14,360,212,6,trace,2.4,0);
    const int order[]={3,6,1,4,0,5,7,2};
    unsigned live=m.contacts|(m.contacts>>8)|(m.contacts>>16)|(m.contacts>>24);
    int engaged=lround(activity*8);
    for(int i=0;i<8;i++){
        int x=43+(i%4)*83,y=35+(i/4)*88;
        bool closed=m.busy?(live>>i)&1:order[i]<engaged;
        if(i%4==0)cabLine(c,43,y,358,y,phosphor.text,2.4);
        for(int j=0;j<2;j++){
            int a=x+j*66,d=j?-1:1;
            cabLine(c,a,y,a,y+62,trace,2.4);
            cabLine(c,a,y+22,a+d*12,y+22,trace,2.4);
            cabLine(c,a,y+62,a+d*13,y+62,trace,2.4);
            cabCircle(c,a+d*13,y+62,3.5,phosphor.field,edge,2.4);
        }
        cabStroke(c,edge,2.4);
        for(int j=0;j<3;j++)CGContextAddArc(c,x+19+j*14,y+22,7,M_PI,2*M_PI,false);
        CGContextStrokePath(c);
        cabLine(c,x+13,y+62,x+(closed?53:50),y+(closed?62:45),closed?phosphor.accent[1]:edge,3);
    }
    cabLine(c,48,208,88,208,trace,4);
    cabLine(c,98,208,158,208,trace,4);
    cabLine(c,299,208,354,208,trace,4);
    cutDashes(c,178,208,102,5,5,7,phosphor.accent[0]);
}

static void drawCutawayArt(CGContextRef c,int model,Motion m,float phase,float activity){
    CGFloat position=m.busy?m.position:activity;
    CGContextSaveGState(c);
    CGContextSetLineCap(c,kCGLineCapButt);
    CGContextSetLineDash(c,0,NULL,0);
    CGContextSetLineJoin(c,kCGLineJoinRound);
    switch(model){
        case mainframe: cutProcessor(c,phase,activity); break;
        case winchester: cutWinchester(c,phase+(-20+235*activity)*M_PI/180,position); break;
        case scsiDrive: cutScsi(c,position); break;
        case dotMatrix: cutPrinter(c,position); break;
        case tapeUnit: cutTape(c,phase,activity); break;
        case cardReader: cutCard(c,position); break;
        case relayComputer: cutRelays(c,m,activity); break;
    }
    CGContextRestoreGState(c);
}
