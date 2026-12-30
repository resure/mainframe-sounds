#include <assert.h>
#include <stdio.h>
#include "engine.h"

static void audition(int model,int activity){
    int slot=slotForModel(model);
    assert(slot>=0 && slotModel[slot]==model);
    audio.solo=slot+1;
    audio.strip[slot].activity=activity;
    audio.strip[slot].frequency=100;
    audio.strip[slot].volume=100;
    audio.strip[slot].pan=0;
    audio.playing=true;
}

static void backgroundTest(void){
    for(int model=winchester;model<=mainframe;model++){
        Bank idle={.speed=1},busy=idle,fan=idle;
        double hum=0,work=0,air=0;
        for(int i=0;i<48000;i++){
            float motor=sourceSample(&idle,model,0,0);
            float action=sourceSample(&busy,model,.85f,0)-motor;
            float wash=sourceSample(&fan,model,0,1)-motor;
            hum+=motor*motor;
            work+=action*action;
            air+=wash*wash;
        }
        double idleRms=sqrt(hum/48000),actionRms=sqrt(work/48000),fanRms=sqrt(air/48000);
        assert(idleRms>.004 && idleRms<.020);
        assert(actionRms>2.5*idleRms && actionRms>(model==mainframe?.020:.050));
        assert(fanRms>.045 && fanRms<.090);
    }
    puts("Quiet idle motors, distinct seeks and processor activity, and independent fan levels OK");
}

static int workloads(void){
    unsigned seen[count]={0};
    float slow=1,fast=0;
    uint32_t coils=0;
    int cards=0,returns=0;
    for(int i=0;i<count;i++){
        audition(i,85);
        int slot=slotForModel(i);
        for(int j=0;j<2400;j++){
            Stereo buf[frames];
            render(buf);
            Motion view=audio.scope.motion[slot];
            assert(view.model==i && isfinite(view.energy));
            if(i<mainframe){
                Drive *d=&audio.banks[slot].drive;
                if(d->burst) seen[i]|=1u<<d->task;
            }else if(i==cardReader){
                assert(view.position>=0 && view.position<=1);
                if(view.position>.75f)cards++;
            }else if(i==relayComputer){
                coils|=view.contacts;
                if(!view.contacts && coils)returns++;
            }else{
                Machine *m=&audio.banks[slot].machine;
                if(i==mainframe && m->load) seen[i]|=1u<<m->stage;
                if(i==tapeUnit && m->load) seen[i]|=m->direction<0?1:2;
                if(i==dotMatrix && m->stage==1){
                    slow=fminf(slow,m->drive);
                    fast=fmaxf(fast,m->drive);
                }
            }
        }
    }
    assert(cards>30 && __builtin_popcount(coils)>16 && returns>50);
    return seen[winchester]==15 && seen[scsiDrive]==15 && seen[mainframe]==15 &&
           seen[tapeUnit]==3 && fast-slow>.1f;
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
    audio.solo=0;
    audio.linked=false;
    audio.playing=true;
    int disk=slotForModel(winchester),scsi=slotForModel(scsiDrive);
    int printer=slotForModel(dotMatrix);
    audio.strip[disk].activity=85;
    audio.strip[scsi].activity=20;
    for(int i=0;i<500;i++)render(buf);
    if(audio.banks[disk].drive.rng==audio.banks[scsi].drive.rng)return 6;
    if(audio.banks[disk].activity<=audio.banks[scsi].activity)return 7;
    for(int i=0;i<channels;i++)if((audio.scope.peaks[i]>0)!=audio.strip[i].enabled)return 8;
    audio.strip[disk].volume=0;
    audio.strip[printer].enabled=false;
    for(int i=0;i<24;i++)render(buf);
    if(audio.scope.peaks[disk] || audio.scope.peaks[printer] || !audio.scope.peaks[scsi])return 9;
    audio.volume=100;
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=true;
        audio.strip[i].volume=audio.strip[i].activity=100;
    }
    for(int i=0;i<1200;i++){
        if(i && i%43==0) audio.strip[i%channels].enabled=!audio.strip[i%channels].enabled;
        render(buf);
        for(int j=0;j<frames;j++)if(!(fabsf(buf[j].left)<1 && fabsf(buf[j].right)<1))return 10;
    }
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    return audio.quiet?0:11;
}

static void stereoTest(void){
    Stereo buf[frames];
    audio.playing=true;
    int cpu=slotForModel(mainframe);
    for(int i=0;i<channels;i++)audio.strip[i].enabled=i==cpu;
    audio.strip[cpu].activity=0;
    for(int pan=-100;pan<=100;pan+=50){
        audio.strip[cpu].pan=pan;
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
    int disk=slotForModel(winchester),scsi=slotForModel(scsiDrive);
    audio.strip[cpu].enabled=false;
    audio.strip[disk].enabled=audio.strip[scsi].enabled=true;
    audio.strip[disk].pan=-100;
    audio.strip[scsi].pan=100;
    for(int i=0;i<160;i++)render(buf);
    for(int pass=0;pass<2;pass++){
        audio.strip[disk].volume=pass?100:0;
        audio.strip[scsi].enabled=!pass;
        for(int i=0;i<24;i++)render(buf);
        assert(audio.scope.peaks[pass?disk:scsi]>0);
        float peak=0;
        for(int i=0;i<frames;i++){
            assert((pass?buf[i].right:buf[i].left)==0);
            peak=fmaxf(peak,fabsf(pass?buf[i].left:buf[i].right));
        }
        assert(peak>.001f);
    }
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    assert(audio.quiet);
    puts("Stereo center, intermediate balance and independent drive outputs OK");
}

static void soloTest(void){
    Stereo buf[frames];
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=i%2==0;
        audio.strip[i].pan=25*(i-3);
        audio.strip[i].activity=60+i;
        audio.strip[i].volume=80-i;
    }
    for(int linked=0;linked<=1;linked++){
        audio.linked=linked;
        audio.playing=true;
        for(int model=-1;model<=count;model++){
            int solo=model<0 || model==count?0:slotForModel(model)+1;
            audio.solo=solo;
            bool hadJob=false;
            for(int b=0;b<170;b++){
                render(buf);
                if(solo || !linked)assert(!audio.scope.jobNumber && !audio.scope.jobRow);
                if(audio.scope.jobRow)hadJob=true;
            }
            assert(hadJob==(linked && !solo));
            assert(audio.linked==linked && audio.solo==solo);
            for(int i=0;i<channels;i++){
                bool audible=solo?i+1==solo:i%2==0;
                assert(audio.strip[i].enabled==(i%2==0));
                assert(audio.strip[i].pan==25*(i-3));
                assert(audio.strip[i].activity==60+i && audio.strip[i].volume==80-i);
                assert(audio.scope.motion[i].model==(audible?slotModel[i]:-1));
                assert((audio.scope.peaks[i]>0)==audible);
                if(audible)assert(fabsf(audio.banks[i].pan-audio.strip[i].pan*.01f)<1e-6f);
            }
        }
        audio.playing=false;
        for(int i=0;i<20;i++)render(buf);
        assert(audio.quiet);
    }
    puts("Solo isolation, saved channel settings and linked or independent mix restoration OK");
}

static void linkedTest(void){
    Stereo buf[frames];
    const int order[]={cardReader,relayComputer,mainframe,winchester,scsiDrive,tapeUnit,dotMatrix};
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=true;
        audio.strip[i].activity=slotModel[i]==dotMatrix?10:75;
        audio.strip[i].frequency=100;
    }
    audio.playing=audio.linked=true;
    int last=0,step=0;
    unsigned heard=0;
    for(int i=0;i<1500;i++){
        render(buf);
        int current=audio.scope.jobRow;
        if(current)assert(audio.scope.jobModel==slotModel[current-1]);
        if(last && current!=last)assert(!current && audio.jobs.pause>0);
        if(current && !last && audio.scope.jobNumber==1){
            assert(step<channels && current==slotForModel(order[step])+1);
            step++;
        }
        last=current;
        for(int j=0;j<channels;j++){
            Bank *bank=&audio.banks[j];
            int model=slotModel[j];
            if(j+1!=current)assert(!workInProgress(bank,model));
            if(current==j+1 && audio.scope.jobNumber==1){
                float meter=audio.scope.motion[j].energy;
                if(meter>0)heard|=1u<<j;
            }
        }
    }
    assert(step==channels && heard==(1u<<channels)-1 && audio.scope.jobNumber>1);
    for(int i=0;i<channels;i++)audio.strip[i].activity=0;
    for(int i=0;i<70;i++){
        render(buf);
        assert(!audio.scope.jobRow && !audio.jobs.pending);
        for(int j=0;j<channels;j++)assert(!workInProgress(&audio.banks[j],slotModel[j]));
    }
    int disk=slotForModel(winchester),scsi=slotForModel(scsiDrive);
    audio.strip[disk].activity=audio.strip[scsi].activity=100;
    unsigned seen=0;
    for(int i=0;i<400;i++){
        render(buf);
        int row=audio.scope.jobRow;
        if(row){
            assert(row==disk+1 || row==scsi+1);
            seen|=1u<<(row-1);
            if(row==disk+1 && (seen&(1u<<scsi)))break;
        }
    }
    assert(seen==((1u<<disk)|(1u<<scsi)) && audio.scope.jobRow==disk+1);
    audio.strip[disk].enabled=false;
    bool resumed=false;
    for(int i=0;i<150;i++){
        render(buf);
        assert(!workInProgress(&audio.banks[disk],winchester));
        if(audio.scope.jobRow){
            assert(audio.scope.jobRow==scsi+1 && audio.scope.jobModel==scsiDrive);
            resumed=true;
        }
    }
    assert(resumed);
    audio.linked=false;
    render(buf);
    assert(!audio.scope.jobRow && !audio.scope.jobNumber);
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    assert(audio.quiet);
    puts("Seven-stage jobs, pauses, idle rows, live disable and unlinking OK");
}

static void frequencyTest(void){
    const int rates[channels]={100,85,65,10,30,1,0};
    Bank banks[channels]={0};
    Input rows[channels];
    Jobs jobs={.rng=12345};
    for(int i=0;i<channels;i++){
        banks[i].speed=1;
        rows[i]=(Input){.model=slotModel[i],.load=.5f,.frequency=rates[i]*.01f};
    }
    int hits[channels]={0},number=0;
    for(int n=1;n<=1000;n++){
        unsigned units=scheduleWork(&jobs,banks,rows,true,.5f);
        assert(jobs.number==number%99+1 && units);
        number=jobs.number;
        while(jobs.pending || jobs.active){
            assert(jobs.number==number);
            jobs.pause=0;
            unsigned next=scheduleWork(&jobs,banks,rows,true,.5f);
            assert(!(units&next));
            units|=next;
        }
        jobs.pause=0;
        for(int i=0;i<channels;i++){
            hits[i]+=!!(units&(1u<<i));
            assert(fabs(hits[i]-n*rates[i]*.01)<1.001);
        }
    }
    assert(hits[0]==1000 && !hits[6]);
    printf("Printer at 10%% joined %d of 1000 linked jobs. All seven workload shares OK\n",hits[3]);
}

static void intensityTest(void){
    int reader=slotForModel(cardReader);
    Stereo buf[frames];
    for(int linked=0;linked<=1;linked++){
        int duration[2]={0},pause[2]={0};
        for(int k=0;k<2;k++){
            memset(audio.banks,0,sizeof audio.banks);
            audio.jobs=(Jobs){.rng=42};
            audio.solo=0;
            audio.playing=true;
            audio.linked=linked;
            audio.intensity=k?90:10;
            for(int i=0;i<channels;i++)audio.strip[i].enabled=i==reader;
            audio.strip[reader].frequency=100;
            audio.strip[reader].activity=85;
            audio.banks[reader].reader.rng=17;
            audio.banks[reader].speed=1;
            for(int i=0;i<1000;i++){
                render(buf);
                if(workInProgress(&audio.banks[reader],cardReader)){
                    if(pause[k])break;
                    duration[k]++;
                }else pause[k]++;
            }
            assert(duration[k] && pause[k] && audio.banks[reader].reader.group);
            audio.strip[reader].frequency=0;
            render(buf);
            assert(!audio.banks[reader].reader.group && !audio.scope.jobRow);
            audio.strip[reader].frequency=100;
            render(buf);
            assert(audio.banks[reader].reader.group);
            audio.intensity=0;
            for(int b=0;b<120;b++){
                render(buf);
                assert(!audio.banks[reader].reader.group && !audio.scope.jobRow && !audio.jobs.pending);
                assert(audio.scope.peaks[reader]>0);
            }
        }
        assert(duration[1]>duration[0] && pause[1]<pause[0]);
    }
    audio.intensity=50;
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    puts("Intensity changes burst length and pauses. Zero frequency and zero intensity leave idle motors audible");
}

static void printerTest(void){
    Stereo buf[frames];
    audition(dotMatrix,85);
    int slot=slotForModel(dotMatrix);
    int phases=0;
    for(int i=0;i<400;i++){
        render(buf);
        Machine *printer=&audio.banks[slot].machine;
        phases|=1<<printer->stage;
        float p=audio.scope.motion[slot].position;
        assert(p>=0 && p<=1);
        if(!printer->stage || printer->stage==3)assert(!p);
        else assert(p>0 || printer->lineSamples==printer->remaining);
    }
    assert(phases==15);
    audio.strip[slot].activity=0;
    for(int i=0;i<30;i++){
        render(buf);
        if(i>10)assert(!audio.scope.motion[slot].position);
    }
    puts("Printer travel, return, feed and parking OK");
}

static int transitionTest(bool stop){
    Stereo buf[frames];
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    memset(audio.banks,0,sizeof audio.banks);
    audio.solo=0;
    audio.playing=true;
    audio.linked=false;
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=slotModel[i]==mainframe || slotModel[i]==winchester || slotModel[i]==tapeUnit;
        audio.strip[i].activity=65;
        audio.strip[i].frequency=100;
    }
    Drive *disk=&audio.banks[slotForModel(winchester)].drive;
    for(int i=0;i<500;i++){
        render(buf);
        if(disk->burst && !disk->steps && disk->delay<frames)break;
    }
    assert(disk->burst && !disk->steps && disk->delay<frames);
    float position=disk->position;
    audio.linked=true;
    render(buf);
    assert(audio.scope.jobRow==slotForModel(mainframe)+1);
    bool extraSeek=disk->position!=position || disk->burst || disk->steps;
    Machine *tape=&audio.banks[slotForModel(tapeUnit)].machine;
    assert(!tape->stage && !tape->group);
    if(stop)audio.playing=false;
    else audio.solo=slotForModel(mainframe)+1;
    render(buf);
    bool extraRun=tape->stage || tape->group;
    printf("Unscheduled seek on link %d, tape run on %s %d\n",extraSeek,stop?"stop":"solo",extraRun);
    return extraSeek || extraRun;
}

int main(){
 Stereo buf[frames];
 assert(audio.linked && !audio.solo && !audio.playing);
 backgroundTest();
 for(int k=0;k<count;k++){
    for(int n=0;n<=1;n++){
      audition(k,n*80);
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
 soloTest();
 linkedTest();
 frequencyTest();
 intensityTest();
 printerTest();
 int stopped=transitionTest(true);
 if(transitionTest(false) || stopped)return 12;
 return 0;
}
