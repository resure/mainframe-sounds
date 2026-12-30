#pragma once

typedef struct {
    int model;
    float load, level, pan, frequency;
} Input;

typedef struct {
    uint32_t rng;
    unsigned pending, running;
    int number;
    bool linked;
    float pause, stagger, cooldown[channels], credit[channels];
} Jobs;

static const int jobOrder[count]={cardReader,relayComputer,mainframe,winchester,scsiDrive,tapeUnit,dotMatrix};

static float jobRandom(Jobs *jobs){
    jobs->rng=jobs->rng*1664525u+1013904223u;
    return (jobs->rng>>8)*(1.f/16777216.f);
}

static bool workInProgress(const Bank *bank,int model){
    if(model==cardReader)return bank->reader.group>0;
    if(model==relayComputer)return bank->relays.group>0;
    return model<mainframe?bank->drive.burst>0:bank->machine.group>0;
}

static bool ready(const Bank *bank,int model){
    return bank->speed>(model<mainframe?.96f:.78f);
}

static void beginWork(Bank *bank,int model,float duration){
    if(model<mainframe)bank->drive.duration=duration;
    else if(model==cardReader)bank->reader.duration=duration;
    else if(model==relayComputer)bank->relays.duration=duration;
    else bank->machine.duration=duration;
}

static float jobGap(Jobs *jobs){
    return .65f+jobRandom(jobs)*1.7f;
}

static unsigned advanceJobs(Jobs *jobs,Bank *banks,const Input *rows,unsigned eligible,
                            float intensity,float elapsed,float duration){
    jobs->pending&=eligible;
    if(jobs->running){
        jobs->running&=eligible;
        for(unsigned bits=jobs->running;bits;bits&=bits-1){
            int i=__builtin_ctz(bits);
            if(!workInProgress(&banks[i],slotModel[i]))jobs->running&=~(1u<<i);
        }
        if(!jobs->running){
            jobs->pause=jobs->pending?.08f+jobRandom(jobs)*.20f:jobGap(jobs);
            return 0;
        }
        if(!jobs->pending || intensity<=.5f || jobs->stagger<=0)return jobs->running;
        if((jobs->stagger-=frames/48000.f)>0 || jobRandom(jobs)>=1.9f*(intensity-.5f))return jobs->running;
    }
    if(jobs->pause>0 && (jobs->pause-=elapsed)>0)return 0;
    if(!jobs->pending){
        jobs->number=jobs->number%99+1;
        for(int i=0;i<channels;i++){
            if(!(eligible&(1u<<i)))continue;
            // Carry fractional work forward to avoid long unlucky gaps on rare units.
            jobs->credit[i]+=rows[i].frequency;
            if(rows[i].frequency>=1 || jobs->credit[i]>jobRandom(jobs)){
                jobs->pending|=1u<<i;
                jobs->credit[i]-=1;
            }
        }
        if(!jobs->pending){
            jobs->pause=jobGap(jobs);
            return 0;
        }
    }
    for(int k=0;k<count;k++){
        int model=jobOrder[k];
        int i=slotForModel(model);
        if(!(jobs->pending&(1u<<i)))continue;
        if(!ready(&banks[i],model))return jobs->running;
        beginWork(&banks[i],model,duration);
        jobs->pending&=~(1u<<i);
        jobs->stagger=0;
        if(!jobs->running && jobs->pending)
            jobs->stagger=intensity>.5f?.14f+.20f*jobRandom(jobs):.24f;
        jobs->running|=1u<<i;
        return jobs->running;
    }
    return 0;
}

static unsigned scheduleWork(Jobs *jobs,Bank *banks,const Input *rows,bool linked,float intensity){
    unsigned eligible=0;
    for(int i=0;i<channels;i++){
        if(rows[i].model>=0 && rows[i].load>0 && rows[i].frequency>0)eligible|=1u<<i;
    }
    if(!eligible || intensity<=0 || linked!=jobs->linked)*jobs=(Jobs){.rng=jobs->rng,.linked=linked};
    if(!eligible || intensity<=0)return 0;
    float duration=1.25f*(.4f+intensity*(1.52f-.64f*intensity));
    float elapsed=(frames/48000.f)*exp2f((intensity-.5f)*5.f);
    if(linked)return advanceJobs(jobs,banks,rows,eligible,intensity,elapsed,duration);
    for(int i=0;i<channels;i++){
        int model=rows[i].model;
        unsigned bit=1u<<i;
        if(!(eligible&bit)){
            jobs->running&=~bit;
            jobs->cooldown[i]=0;
            continue;
        }
        if(jobs->running&bit){
            if(workInProgress(&banks[i],model))continue;
            jobs->running&=~bit;
            jobs->cooldown[i]=.5f+jobRandom(jobs);
        }
        float gap=.16f+1.6f*(1.f/rows[i].frequency-1.f);
        if(!ready(&banks[i],model) || (jobs->cooldown[i]-=elapsed/gap)>0)continue;
        beginWork(&banks[i],model,duration);
        jobs->running|=bit;
    }
    return jobs->running;
}
