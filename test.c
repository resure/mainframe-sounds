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
    const double lowPass=1-exp(-2*M_PI*200/48000);
    for(int model=0;model<count;model++){
        Bank idle={.speed=1},busy=idle,fan=idle,both=idle;
        double work=0,air=0,bass=0,low=0,treble=0,previous=0;
        for(int i=0;i<48000;i++){
            float silent=sourceSample(&idle,model,0,0);
            float action=sourceSample(&busy,model,.85f,0);
            float wash=sourceSample(&fan,model,0,1);
            float mix=sourceSample(&both,model,.85f,1);
            assert(silent==0);
            assert(fabsf(mix-action-wash)<.000001f);
            work+=action*action;
            air+=wash*wash;
            low+=lowPass*(wash-low);
            bass+=low*low;
            treble+=(wash-previous)*(wash-previous);
            previous=wash;
            if(i%frames==frames-1){
                Motion a=motion(&busy,model),b=motion(&both,model);
                assert(a.busy==b.busy && a.energy==b.energy);
                assert(a.position==b.position && a.contacts==b.contacts);
            }
        }
        double actionRms=sqrt(work/48000),fanRms=sqrt(air/48000);
        assert(actionRms>(model<mainframe?.050:model==mainframe?.020:.012));
        assert(fanRms>(model<=mainframe?.045:.001) && fanRms<.090);
        assert(sqrt(bass/48000)<.033);
        if(model<=dotMatrix)assert(treble>.10*air && treble<.65*air);
    }
    puts("Silent idle at zero Fan, reduced bass and independent work sounds and timing OK");
}

static double idleEnergy(int warmup,int blocks){
    Stereo buf[frames];
    for(int i=0;i<warmup;i++)render(buf);
    double energy=0;
    for(int b=0;b<blocks;b++){
        render(buf);
        for(int i=0;i<frames;i++)energy+=buf[i].left*buf[i].left+buf[i].right*buf[i].right;
    }
    return energy/blocks;
}

static void fanLevelTest(void){
    int fan=audio.fan,intensity=audio.intensity;
    audio.intensity=0;
    audio.playing=true;
    for(int i=0;i<channels;i++)audio.banks[i].fan.rng=(i+1u)*0x23572d47u;
    const int levels[]={5,18,50,100,0};
    double rms[5];
    for(int i=0;i<5;i++){
        audio.fan=levels[i];
        rms[i]=sqrt(idleEnergy(i?20:180,48)/(2*frames));
    }
    assert(rms[0]>.0001 && rms[0]<.0004);
    assert(rms[1]>.0007 && rms[1]<.0016);
    assert(rms[2]>.003 && rms[2]<.007);
    assert(rms[3]>.012 && rms[3]<.022);
    assert(rms[4]==0);
    audio.playing=false;
    idleEnergy(20,1);
    audio.fan=fan;
    audio.intensity=intensity;
    puts("Quiet Fan range, full-room level and fade to silence OK");
}

static void fanFadeTest(void){
    int saved=audio.fan;
    int row=audio.solo-1;
    assert(row>=0 && row<channels);
    audio.fan=0;
    double silent=idleEnergy(20,4);
    Fan start=audio.banks[row].fan;
    audio.fan=100;
    double rising=idleEnergy(0,1);
    double full=idleEnergy(4,8);
    audio.fan=0;
    double falling=idleEnergy(0,1);
    double settled=idleEnergy(20,4);
    audio.banks[row].fan=start;
    audio.fan=50;
    double middle=idleEnergy(5,8);
    assert(!silent && !settled);
    assert(middle>.09*full && middle<.11*full);
    assert(rising>0 && rising<.8*full);
    assert(falling>0 && falling<.9*full);
    audio.fan=saved;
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
                assert(view.position==d->position && view.position>=0 && view.position<=1);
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
    int savedFan=audio.fan;
    audio.fan=50;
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
    audio.fan=savedFan;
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
                if(solo || !linked)assert(!audio.scope.jobNumber && !audio.scope.jobRows);
                if(audio.scope.jobRows)hadJob=true;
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

static unsigned rowBit(int model){
    return 1u<<slotForModel(model);
}

static void linkedTest(void){
    Stereo buf[frames];
    int savedFan=audio.fan;
    audio.fan=0;
    const int order[]={cardReader,relayComputer,mainframe,winchester,scsiDrive,tapeUnit,dotMatrix};
    for(int i=0;i<channels;i++){
        audio.strip[i].enabled=true;
        audio.strip[i].activity=slotModel[i]==dotMatrix?10:75;
        audio.strip[i].frequency=100;
    }
    audio.playing=audio.linked=true;
    int step=0;
    unsigned last=0,heard=0;
    for(int i=0;i<1500;i++){
        render(buf);
        unsigned current=audio.scope.jobRows;
        assert(__builtin_popcount(current)<=1);
        if(last && current!=last)assert(!current && audio.jobs.pause>0);
        if(current && !last && audio.scope.jobNumber==1){
            assert(step<channels && current==rowBit(order[step]));
            step++;
        }
        last=current;
        for(int j=0;j<channels;j++){
            Bank *bank=&audio.banks[j];
            int model=slotModel[j];
            if(!(current&(1u<<j)))assert(!workInProgress(bank,model));
            else if(audio.scope.jobNumber==1){
                assert(audio.scope.motion[j].model==model);
                float meter=audio.scope.motion[j].energy;
                if(meter>0 && audio.scope.peaks[j]>.001f)heard|=1u<<j;
            }
        }
    }
    assert(step==channels && heard==(1u<<channels)-1 && audio.scope.jobNumber>1);
    for(int i=0;i<channels;i++)audio.strip[i].activity=0;
    for(int i=0;i<150;i++){
        render(buf);
        assert(!audio.scope.jobRows && !audio.jobs.pending);
        for(int j=0;j<channels;j++){
            assert(!workInProgress(&audio.banks[j],slotModel[j]));
            if(i>=140)assert(audio.scope.peaks[j]==0);
        }
    }
    audio.fan=savedFan;
    int disk=slotForModel(winchester),scsi=slotForModel(scsiDrive);
    audio.strip[disk].activity=audio.strip[scsi].activity=100;
    unsigned seen=0;
    for(int i=0;i<400;i++){
        render(buf);
        unsigned rows=audio.scope.jobRows;
        if(rows){
            assert(rows==(1u<<disk) || rows==(1u<<scsi));
            seen|=rows;
            if(rows==(1u<<disk) && (seen&(1u<<scsi)))break;
        }
    }
    assert(seen==((1u<<disk)|(1u<<scsi)) && audio.scope.jobRows==(1u<<disk));
    audio.strip[disk].enabled=false;
    bool resumed=false;
    for(int i=0;i<150;i++){
        render(buf);
        assert(!workInProgress(&audio.banks[disk],winchester));
        if(audio.scope.jobRows){
            assert(audio.scope.jobRows==(1u<<scsi) && audio.scope.motion[scsi].model==scsiDrive);
            resumed=true;
        }
    }
    assert(resumed);
    audio.linked=false;
    render(buf);
    assert(!audio.scope.jobRows && !audio.scope.jobNumber);
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    assert(audio.quiet);
    puts("Seven-stage jobs, pauses, idle rows, live disable and unlinking OK");
}

static void defaultPacingTest(void){
    Stereo buf[frames];
    int starts[channels]={0},blocks[channels]={0},total=0;
    audio.playing=true;
    audio.jobs.rng=12345;
    unsigned previous=0;
    for(int b=0;b<120*48000/frames;b++){
        render(buf);
        unsigned running=audio.scope.jobRows;
        if(running){
            int i=__builtin_ctz(running);
            blocks[i]++;
            if(!previous){
                starts[i]++;
                total++;
            }
        }
        previous=running;
    }
    assert(total>=70 && total<=106);
    for(int model=winchester;model<=mainframe;model++){
        int i=slotForModel(model);
        assert(starts[i]>0);
        float seconds=blocks[i]*frames/(48000.f*starts[i]);
        if(model==mainframe)assert(seconds>1.1f);
        else assert(seconds>(model==scsiDrive?.30f:.45f));
    }
    printf("Default linked mix: %.1f starts per minute\n",total*.5);
    audio.playing=false;
    for(int b=0;b<20;b++)render(buf);
    memset(audio.banks,0,sizeof audio.banks);
    audio.jobs=(Jobs){0};
}

static void legacyCadenceTest(void){
    const int starts[][channels+1]={{0,11,22,45,70,101,114,282},{0,5,10,20,31,45,51,122}};
    Bank banks[channels]={0};
    Input rows[channels];
    for(int i=0;i<channels;i++){
        banks[i].speed=1;
        rows[i]=(Input){.model=slotModel[i],.load=.5f,.frequency=1};
    }
    for(int k=0;k<2;k++){
        Jobs jobs={.rng=12345};
        int step=0;
        for(int block=0;block<=starts[k][channels];block++){
            unsigned running=scheduleWork(&jobs,banks,rows,true,k?.5f:.25f);
            if(!running)continue;
            assert(step<=channels && block==starts[k][step]);
            assert(running==rowBit(jobOrder[step%channels]));
            step++;
        }
        assert(step==channels+1 && jobs.number==2);
    }
}

static void frequencyTest(float intensity){
    const int rates[channels]={100,85,65,10,30,1,0};
    Bank banks[channels]={0};
    int *remaining[channels];
    Input rows[channels];
    Jobs jobs={.rng=12345};
    for(int i=0;i<channels;i++){
        int model=slotModel[i];
        banks[i].speed=1;
        rows[i]=(Input){.model=model,.load=.5f,.frequency=rates[i]*.01f};
        if(model<mainframe)remaining[i]=&banks[i].drive.burst;
        else if(model==cardReader)remaining[i]=&banks[i].reader.group;
        else if(model==relayComputer)remaining[i]=&banks[i].relays.group;
        else remaining[i]=&banks[i].machine.group;
    }
    int hits[channels]={0},pairs=0;
    for(int n=1;n<=1000;n++){
        unsigned units=0,previous=0;
        int blocks=0;
        do{
            unsigned running=scheduleWork(&jobs,banks,rows,true,intensity);
            unsigned started=running&~previous;
            blocks++;
            assert(blocks<500 && jobs.number==(n-1)%99+1);
            assert(__builtin_popcount(running)<=2 && __builtin_popcount(started)<=1);
            assert(!(units&started));
            if(started && running!=started)pairs++;
            units|=started;
            previous=running;
            for(int i=0;i<channels;i++){
                if(!(running&(1u<<i)))continue;
                if(started&(1u<<i))*remaining[i]=24;
                else --*remaining[i];
            }
        }while(jobs.pending || jobs.running);
        jobs.pause=0;
        for(int i=0;i<channels;i++){
            hits[i]+=!!(units&(1u<<i));
            assert(fabs(hits[i]-n*rates[i]*.01)<1.001);
        }
    }
    assert(hits[0]==1000 && !hits[6] && (pairs>0)==(intensity>.5f));
    printf("Intensity %.0f%%, printer at 10%% joined %d of 1000 jobs. All workload shares OK\n",100*intensity,hits[3]);
}

static void prepareJob(int intensity,unsigned seed,unsigned enabled){
    memset(audio.banks,0,sizeof audio.banks);
    audio.jobs=(Jobs){.rng=seed};
    audio.playing=audio.linked=true;
    audio.solo=0;
    audio.intensity=intensity;
    for(int i=0;i<channels;i++){
        audio.banks[i].speed=1;
        audio.strip[i].enabled=!!(enabled&(1u<<i));
        audio.strip[i].frequency=100;
        audio.strip[i].activity=85;
    }
}

static unsigned renderBusy(void){
    Stereo buf[frames];
    render(buf);
    unsigned busy=0;
    for(int i=0;i<channels;i++)
        if(workInProgress(&audio.banks[i],slotModel[i]))busy|=1u<<i;
    if(audio.linked && !audio.solo){
        assert(!(busy&~audio.scope.jobRows));
        assert(__builtin_popcount(audio.scope.jobRows)<=2);
    }else assert(!audio.scope.jobRows && !audio.scope.jobNumber);
    return busy;
}

static int openingPairs(int intensity){
    unsigned first=rowBit(cardReader),second=rowBit(relayComputer);
    int pairs=0;
    for(unsigned seed=1;seed<=100;seed++){
        prepareJob(intensity,seed,first|second);
        for(int b=0;b<24;b++){
            unsigned busy=renderBusy();
            assert(audio.scope.jobNumber==1 && busy==audio.scope.jobRows && (busy&first));
            if(busy&second){
                assert(b>=4);
                assert(audio.scope.peaks[slotForModel(cardReader)]>0);
                assert(audio.scope.peaks[slotForModel(relayComputer)]>0);
                pairs++;
                break;
            }
        }
    }
    return pairs;
}

static unsigned startPair(void){
    prepareJob(50,12345,(1u<<channels)-1);
    unsigned busy=renderBusy();
    assert(busy==rowBit(cardReader));
    audio.intensity=100;
    for(int i=0;i<24 && __builtin_popcount(busy)<2;i++)busy=renderBusy();
    assert(busy==(rowBit(cardReader)|rowBit(relayComputer)));
    return busy;
}

static void overlapTest(void){
    const int levels[]={25,50,51,75,100};
    int previous=0,savedFan=audio.fan;
    audio.fan=0;
    audio.airflow=0;
    for(int i=0;i<5;i++){
        int pairs=openingPairs(levels[i]);
        if(levels[i]<=50)assert(!pairs);
        else assert(pairs>previous);
        printf("%d%% intensity, %d of 100 jobs opened with overlapping sounds\n",levels[i],pairs);
        previous=pairs;
    }
    unsigned pair=startPair();
    audio.intensity=50;
    renderBusy();
    assert(audio.scope.jobRows==pair);
    bool finished=false,resumed=false;
    for(int b=0;b<200;b++){
        renderBusy();
        if(audio.scope.jobRows!=pair)finished=true;
        if(finished)assert(__builtin_popcount(audio.scope.jobRows)<=1);
        if(audio.scope.jobRows&~pair)resumed=true;
    }
    assert(resumed);
    startPair();
    audio.strip[slotForModel(cardReader)].enabled=false;
    audio.strip[slotForModel(mainframe)].frequency=0;
    renderBusy();
    assert(audio.scope.jobRows==rowBit(relayComputer));
    assert(!(audio.jobs.pending&rowBit(mainframe)));
    startPair();
    audio.solo=slotForModel(scsiDrive)+1;
    unsigned solo=renderBusy();
    assert(solo==rowBit(scsiDrive));
    startPair();
    audio.linked=false;
    unsigned independent=renderBusy();
    assert(__builtin_popcount(independent)>2);
    startPair();
    audio.intensity=0;
    unsigned idle=renderBusy();
    assert(!idle && !audio.scope.jobNumber && !audio.jobs.pending);
    startPair();
    audio.playing=false;
    unsigned stopped=renderBusy();
    assert(!stopped && !audio.scope.jobNumber && !audio.jobs.pending);
    audio.fan=savedFan;
    puts("Live intensity, eligibility, solo, independent mix and stop during a pair OK");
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
            assert(!audio.banks[reader].reader.group && !audio.scope.jobRows);
            audio.strip[reader].frequency=100;
            render(buf);
            assert(audio.banks[reader].reader.group);
            audio.intensity=0;
            for(int b=0;b<120;b++){
                render(buf);
                assert(!audio.banks[reader].reader.group && !audio.scope.jobRows && !audio.jobs.pending);
                assert(audio.scope.peaks[reader]>0);
            }
        }
        assert(duration[1]>duration[0] && pause[1]<pause[0]);
    }
    audio.intensity=50;
    audio.playing=false;
    for(int i=0;i<20;i++)render(buf);
    puts("Intensity changes burst length and pauses. Fan remains audible when work stops");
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
    assert(audio.scope.jobRows==rowBit(mainframe));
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
 defaultPacingTest();
 backgroundTest();
 fanLevelTest();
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
      if(!n)fanFadeTest();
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
 legacyCadenceTest();
 frequencyTest(.5f);
 frequencyTest(1);
 overlapTest();
 intensityTest();
 printerTest();
 int stopped=transitionTest(true);
 if(transitionTest(false) || stopped)return 12;
 return 0;
}
