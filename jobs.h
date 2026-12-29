#pragma once

typedef struct {
    int model;
    float load, level, pan;
} Input;

typedef struct {
    uint32_t rng;
    unsigned pending;
    int active, model, pause, number;
    float cooldown[channels];
    int previous[channels];
} Jobs;

static float jobRandom(Jobs *jobs){
    jobs->rng=jobs->rng*1664525u+1013904223u;
    return (jobs->rng>>8)*(1.f/16777216.f);
}

static bool workInProgress(const Bank *bank,int model){
    return model<2?bank->drives[model].burst>0:bank->machines[model-2].group>0;
}

static void advanceJobs(Jobs *jobs,Bank *banks,const Input *rows){
    unsigned ready=0;
    for(int i=0;i<channels;i++){
        int model=rows[i].model;
        float load=rows[i].load;
        bool idle=load==0 || model<0;
        if(jobs->previous[i]!=model || idle){
            jobs->previous[i]=model;
            jobs->cooldown[i]=0;
            jobs->pending&=~(1u<<i);
        }
        if(idle) continue;
        if(jobs->cooldown[i]>0){
            int gap=model==4?print_interval(load,1):gap_samples(load,1,0);
            jobs->cooldown[i]-=(float)frames/gap;
        }
        if(jobs->cooldown[i]<=0)ready|=1u<<i;
    }
    if(jobs->active){
        int i=jobs->active-1;
        if(rows[i].model==jobs->model && rows[i].load>0){
            if(workInProgress(&banks[i],jobs->model))return;
            jobs->cooldown[i]=.3f+jobRandom(jobs);
        }
        jobs->active=0;
        jobs->pause=jobs->pending?3400+jobRandom(jobs)*7400:12000+jobRandom(jobs)*31000;
        return;
    }
    if(jobs->pause>0){
        jobs->pause-=frames;
        return;
    }
    if(!jobs->pending){
        if(!ready)return;
        jobs->pending=ready;
        jobs->number=jobs->number%99+1;
    }
    static const int order[]={2,0,1,3,4};
    for(int k=0;k<count;k++){
        int model=order[k];
        for(int i=0;i<channels;i++){
            if(!(jobs->pending&(1u<<i)) || rows[i].model!=model)continue;
            Bank *bank=&banks[i];
            if(bank->speed[model]<=(model<2?.96f:.78f))return;
            if(model<2){
                Drive *disk=&bank->drives[model];
                if(!disk->burst) disk->idle=disk->delay=0;
            }else{
                Machine *machine=&bank->machines[model-2];
                if(!machine->group) machine->remaining=0;
            }
            jobs->pending&=~(1u<<i);
            jobs->active=i+1;
            jobs->model=model;
            return;
        }
    }
}
