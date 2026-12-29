#include <assert.h>
#include <stdio.h>
#include "engine.h"
static int workloads(void){
    unsigned seen[count]={0};
    float slow=1,fast=0;
    audio.playing=true;
    audio.load=85;
    for(int i=0;i<count;i++){
        audio.selected=i;
        for(int j=0;j<2400;j++){
            Stereo buf[frames];
            render(buf);
            if(i<2){
                Drive *d=&audio.banks[0].drives[i];
                if(d->burst) seen[i]|=1u<<d->task;
            }else{
                Machine *m=&audio.banks[0].machines[i-2];
                if(i==2 && m->load) seen[i]|=1u<<m->stage;
                if(i==3 && m->load) seen[i]|=m->direction<0?1:2;
                if(i==4 && m->stage==1){
                    slow=fminf(slow,m->drive);
                    fast=fmaxf(fast,m->drive);
                }
            }
        }
    }
    return seen[0]==15 && seen[1]==15 && seen[2]==15 && seen[3]==3 && fast-slow>.1f;
}

static int mixerTest(void){
    Stereo buf[frames];
    audio.playing=false;
    for(int i=0;i<20;i++) render(buf);
    for(int kind=1;kind<=3;kind++){
        audio.click=kind;
        float peak=0;
        for(int i=0;i<12;i++){
            render(buf);
            for(int j=0;j<frames;j++) peak=fmaxf(peak,fabsf(buf[j].left));
        }
        if(peak<.005f || peak>.5f || !audio.quiet)return 5;
    }
    seedBanks();
    audio.mixing=audio.playing=true;
    audio.strip[2].model=0;
    for(int i=0;i<500;i++)render(buf);
    if(audio.banks[2].drives[0].rng==audio.banks[3].drives[0].rng)return 6;
    if(audio.banks[2].activity<=audio.banks[3].activity)return 7;
    for(int i=0;i<channels;i++)if((audio.scope.peaks[i]>0)!=audio.strip[i].enabled)return 8;
    audio.strip[1].volume=0;
    audio.strip[3].enabled=false;
    for(int i=0;i<24;i++)render(buf);
    if(audio.scope.peaks[1] || audio.scope.peaks[3] || !audio.scope.peaks[2])return 9;
    audio.volume=100;
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=true;
        audio.strip[i].volume=audio.strip[i].activity=100;
    }
    for(int i=0;i<1200;i++){
        if(i%43==0)audio.strip[i%channels].model=i%count;
        render(buf);
        for(int j=0;j<frames;j++)if(!(fabsf(buf[j].left)<1 && fabsf(buf[j].right)<1))return 10;
    }
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    return audio.quiet?0:11;
}

static void stereoTest(void){
    Stereo buf[frames];
    audio.playing=audio.mixing=true;
    for(int i=1;i<channels;i++)audio.strip[i].enabled=false;
    audio.strip[0].model=2;
    audio.strip[0].activity=0;
    for(int pan=-100;pan<=100;pan+=50){
        audio.strip[0].pan=pan;
        for(int i=0;i<80;i++)render(buf);
        double left=0,right=0;
        for(int i=0;i<frames;i++){
            left+=buf[i].left*buf[i].left;
            right+=buf[i].right*buf[i].right;
        }
        assert(left+right>.01);
        assert(fabs((right-left)/(left+right)-pan/100.)<.01);
        if(pan==-100)assert(!right);
        if(pan==100)assert(!left);
    }
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    assert(audio.quiet);
    puts("Stereo center, intermediate balance and isolated outputs OK");
}

static void linkedTest(void){
    Stereo buf[frames];
    const int models[]={4,1,2,0,3},order[]={3,4,2,5,1};
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=true;
        audio.strip[i].model=models[i];
        audio.strip[i].activity=i?75:10;
    }
    audio.playing=audio.linked=true;
    int last=0,step=0;
    unsigned heard=0;
    for(int i=0;i<1500;i++){
        render(buf);
        int current=audio.scope.jobRow;
        if(current && current!=last && audio.scope.jobNumber==1){
            assert(step<channels && current==order[step]);
            step++;
        }
        last=current;
        for(int j=0;j<channels;j++){
            Bank *bank=&audio.banks[j+1];
            int model=models[j];
            if(j+1!=current)assert(!workInProgress(bank,model));
            if(current==j+1 && audio.scope.jobNumber==1){
                float meter=model<2?drive_meter(&bank->drives[model]):machine_meter(&bank->machines[model-2]);
                if(meter>0)heard|=1u<<j;
            }
        }
    }
    assert(step==channels && heard==(1u<<channels)-1 && audio.scope.jobNumber>1);
    for(int i=0;i<channels;i++)audio.strip[i].activity=0;
    render(buf);
    assert(!audio.scope.jobRow);
    audio.strip[1].activity=audio.strip[3].activity=100;
    audio.strip[1].model=0;
    int seen=0;
    for(int i=0;i<400;i++){
        render(buf);
        int row=audio.scope.jobRow;
        if(row){
            assert(row==2 || row==4);
            seen|=1<<row;
        }
    }
    assert(seen==((1<<2)|(1<<4)));
    audio.strip[1].enabled=false;
    audio.strip[3].model=2;
    for(int i=0;i<150;i++){
        render(buf);
        if(audio.scope.jobRow)assert(audio.scope.jobRow==4 && audio.scope.jobModel==2);
    }
    audio.linked=false;
    render(buf);
    assert(!audio.scope.jobRow && !audio.scope.jobNumber);
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    assert(audio.quiet);
    puts("Ordered job events, duplicates, idle rows, live reassignment and unlinking OK");
}

static void printerTest(void){
    Stereo buf[frames];
    audio.mixing=false;
    audio.playing=true;
    audio.selected=4;
    audio.load=85;
    int phases=0;
    for(int i=0;i<400;i++){
        render(buf);
        Machine *printer=&audio.banks[0].machines[2];
        phases|=1<<printer->stage;
        float p=audio.scope.carriage;
        assert(p>=0 && p<=1);
        if(!printer->stage || printer->stage==3)assert(!p);
        else assert(p>0 || printer->lineSamples==printer->remaining);
    }
    assert(phases==15);
    audio.load=0;
    for(int i=0;i<30;i++){
        render(buf);
        if(i>10)assert(!audio.scope.carriage);
    }
    puts("Printer travel, return, feed and parking OK");
}

static int transitionTest(bool stop){
    Stereo buf[frames];
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    memset(audio.banks,0,sizeof audio.banks);
    audio.mixing=audio.playing=true;
    audio.linked=false;
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=i<3;
        audio.strip[i].model=i==0?2:i==1?0:3;
        audio.strip[i].activity=65;
    }
    Drive *disk=&audio.banks[2].drives[0];
    for(int i=0;i<500;i++){
        render(buf);
        if(disk->burst && !disk->steps && disk->delay<frames)break;
    }
    assert(disk->burst && !disk->steps && disk->delay<frames);
    float position=disk->position;
    audio.linked=true;
    render(buf);
    assert(audio.scope.jobRow==1);
    bool extraSeek=disk->position!=position || disk->burst || disk->steps;
    Machine *tape=&audio.banks[3].machines[1];
    assert(!tape->stage && !tape->group);
    if(stop)audio.playing=false;
    else audio.mixing=false;
    render(buf);
    bool extraRun=tape->stage || tape->group;
    printf("Unscheduled seek on link %d, tape run on %s %d\n",extraSeek,stop?"stop":"single",extraRun);
    return extraSeek || extraRun;
}

int main(){
 Stereo buf[frames];
 audio.playing=true;
 for(int k=0;k<5;k++){
    audio.selected=k;
    for(int n=0;n<=1;n++){
      audio.load=n*80;
      double e=0,high=0;float prev=0,peak=0;
      for(int b=0;b<400;b++){
        render(buf);
        if(b<180) continue;
        for(int j=0;j<frames;j++){
          float v=buf[j].left; if(!isfinite(v) || v!=buf[j].right)return 1;
          peak=fmaxf(fabsf(v),peak);
          e+=v*v;high+=(v-prev)*(v-prev);prev=v;
        }
      }
      if(e<.001 || peak>=1) return 2;
      printf("%d %s rms %.4f peak %.4f treble %.5f\n",k,n?"busy":"idle",sqrt(e/(220*frames)),peak,sqrt(high/(220*frames)));
    }
 }
 audio.playing=false;
 for(int j=0;j<20;j++)render(buf);
 if(!audio.quiet) return 3;
 if(!workloads()) return 4;
 puts("Workload variation OK");
 int result=mixerTest();
 if(result)return result;
 puts("Control sounds, mixing and shutdown OK");
 stereoTest();
 linkedTest();
 printerTest();
 int stopped=transitionTest(true);
 if(transitionTest(false) || stopped)return 12;
 return 0;
}
