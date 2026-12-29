#define main panelMain
#include "main.m"
#undef main

static NSBitmapImageRep *capture(Panel *panel,NSRect rect){
    NSBitmapImageRep *image=[panel bitmapImageRepForCachingDisplayInRect:rect];
    if(image.pixelsWide!=rect.size.width || image.pixelsHigh!=rect.size.height || image.samplesPerPixel!=4){
        fprintf(stderr,"Expected a 1x RGBA panel bitmap\n");
        exit(1);
    }
    [panel cacheDisplayInRect:rect toBitmapImageRep:image];
    return image;
}

static void checkRedraw(Panel *panel,NSRect dirty){
    NSBitmapImageRep *full=capture(panel,panel.bounds), *part=capture(panel,dirty);
    for(int y=0;y<part.pixelsHigh;y++)for(int x=0;x<part.pixelsWide;x++){
        NSUInteger expected[4],actual[4];
        [full getPixel:expected atX:x+dirty.origin.x y:y+dirty.origin.y];
        [part getPixel:actual atX:x y:y];
        for(int i=0;i<4;i++){
            if(abs((int)expected[i]-(int)actual[i])<=1)continue;
            fprintf(stderr,"Redraw mismatch at (%.0f,%.0f) in %s, mixer=%d linked=%d\n",
                    x+dirty.origin.x,y+dirty.origin.y,panel.appearance.name.UTF8String,audio.mixing,audio.linked);
            exit(1);
        }
    }
}

static void checkLayout(NSSize size,BOOL full,NSEdgeInsets safe){
    NSRect frame=fittedPanel(size,full,safe);
    if(NSWidth(frame)<=0 || fabs(NSWidth(frame)*536-NSHeight(frame)*800)>.01 ||
       fabs(NSMidX(frame)-size.width/2)>.01 || fabs(NSMidY(frame)-size.height/2)>.01 ||
       (full && (NSMinX(frame)+.01<safe.left || NSMinY(frame)+.01<safe.top ||
                 NSMaxX(frame)>size.width-safe.right+.01 || NSMaxY(frame)>size.height-safe.bottom+.01)) ||
       (!full && !NSEqualRects(frame,R(0,0,size.width,size.height)))){
        fprintf(stderr,"Unexpected panel %s for %s\n",NSStringFromRect(frame).UTF8String,NSStringFromSize(size).UTF8String);
        exit(1);
    }
}

static void checkKeys(Panel *panel){
    NSBitmapImageRep *image=capture(panel,panel.bounds);
    BOOL dark=isDark(panel);
    int first=0;
    for(int i=0;i<=count;i++){
        int top=385;
        for(int y=357;y<top;y++)for(int x=42+123*i;x<142+123*i;x++){
            NSUInteger pixel[4];
            [image getPixel:pixel atX:x y:y];
            if(dark?pixel[0]>175:pixel[0]<120)top=y;
        }
        if(!i)first=top;
        if(top==385 || abs(top-first)>1){
            fprintf(stderr,"Key %d label at %d, expected %d\n",i,top,first);
            exit(1);
        }
    }
}

int main(void){
    @autoreleasepool {
        NSEdgeInsets toolbar=NSEdgeInsetsMake(66,0,0,0);
        checkLayout(NSMakeSize(800,536),NO,toolbar);
        checkLayout(NSMakeSize(2560,1440),YES,toolbar);
        checkLayout(NSMakeSize(1440,900),YES,NSEdgeInsetsZero);
        checkLayout(NSMakeSize(1024,768),YES,toolbar);
        checkLayout(NSMakeSize(3440,1440),YES,NSEdgeInsetsZero);
        Panel *panel=[[Panel alloc] initWithFrame:R(0,0,800,536)];
        panel.clipsToBounds=YES;
        for(NSAppearanceName name in @[NSAppearanceNameAqua,NSAppearanceNameDarkAqua]){
            panel.appearance=[NSAppearance appearanceNamed:name];
            audio.mixing=false;
            audio.playing=true;
            checkKeys(panel);
            checkRedraw(panel,R(41,82,718,209));
            audio.mixing=true;
            for(int linked=0;linked<=1;linked++){
                audio.linked=linked;
                audio.playing=false;
                checkRedraw(panel,R(264,110,12,276));
                audio.playing=true;
                checkRedraw(panel,R(264,110,12,276));
                if(linked)checkRedraw(panel,R(31,68,245,325));
            }
        }
        puts("Fullscreen fit, key alignment and clipped redraws in both themes OK");
    }
    return 0;
}
