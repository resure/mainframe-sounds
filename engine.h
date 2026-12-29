#include <stdlib.h>
#include <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>
#include <os/lock.h>
#include "drives.h"
#include "machines.h"
#include "controls.h"

enum { frames = 1024, count = 5, channels = 5 };
typedef struct {
    float wave[frames], energy, speed, carriage, peaks[channels];
    int model, jobNumber, jobRow, jobModel;
} Scope;

typedef struct {
    atomic_int model, activity, volume;
    atomic_bool enabled;
    atomic_int pan;
} Channel;

typedef struct {
    Drive drives[2];
    Machine machines[3];
    float gain[count], speed[count], level, activity, pan;
} Bank;

typedef struct { float left, right; } Stereo;
#include "jobs.h"

static struct {
    AudioQueueRef queue;
    atomic_int selected, load, volume, fan, click;
    atomic_bool playing, quiet, mixing, linked, queueError, refilled;
    os_unfair_lock lock;
    Scope scope;
    Channel strip[channels];
    Bank banks[channels+1];
    ControlSound control;
    Jobs jobs;
    int tail;
    float level, airflow;
} audio = {
    .fan=18,.volume=35,.load=55,.quiet=true,.lock=OS_UNFAIR_LOCK_INIT,
    .strip={{2,65,94,true,0},{0,42,62,true,-55},{1,26,48,true,55},{4,10,56,true,26},{3,38,65,false,-26}}
};

static void seedBanks(void){
    audio.jobs.rng=arc4random();
    for(int b=0;b<=channels;b++){
        Bank *bank=&audio.banks[b];
        for(int i=0;i<2;i++){
            bank->drives[i].rng=arc4random()|1u;
            bank->drives[i].spindle=bank->drives[i].rng/4294967296.f;
        }
        for(int i=0;i<3;i++){
            bank->machines[i].rng=arc4random()|1u;
            bank->machines[i].fan=bank->machines[i].rng/4294967296.f;
        }
    }
}

static bool mixBank(Bank *bank,Input input,bool linked,const float *air,Stereo *out,float *peak){
    int target=input.model;
    bool sounding=false;
    for(int j=0;j<count;j++) sounding|=bank->gain[j]>0;
    if(!sounding){
        if(target<0) return false;
        bank->pan=input.pan;
    }
    if(linked) bank->activity=input.load;
    float panStep=(input.pan-bank->pan)/frames;
    for(int i=0;i<frames;i++){
        bank->level+=(input.level-bank->level)*.002f;
        if(bank->level<.000001f) bank->level=0;
        bank->activity+=(input.load-bank->activity)*.001f;
        if(bank->activity<.00001f) bank->activity=0;
        float s=0;
        for(int j=0;j<count;j++){
            bool enabled=j==target;
            if(!enabled && bank->gain[j]<=0) continue;
            bank->gain[j]=fminf(1,fmaxf(0,bank->gain[j]+(enabled?1.f/6000:-1.f/9600)));
            bank->speed[j]=fminf(1,fmaxf(0,bank->speed[j]+(enabled?1.f/(j<2?144000:48000):-1.f/24000)));
            float activity=enabled || !linked?bank->activity:0;
            float sample=j<2?drive_sample(&bank->drives[j],j,activity,bank->speed[j],air[i],linked):
                machine_sample(&bank->machines[j-2],j,activity,bank->speed[j],air[i]);
            s+=sample*bank->gain[j];
            if(bank->gain[j]==0) bank->speed[j]=0;
        }
        float v=s*bank->level;
        if(peak) *peak=fmaxf(*peak,fabsf(v));
        float pan=bank->pan+panStep*(i+1);
        out[i].left+=v*sqrtf(fmaxf(0,1-pan));
        out[i].right+=v*sqrtf(fmaxf(0,1+pan));
    }
    bank->pan=input.pan;
    return true;
}

static void render(Stereo *out) {
    int selected=audio.selected;
    bool on=audio.playing, mix=audio.mixing;
    float volume=audio.volume*.01f, fan=audio.fan*.01f;
    float air[frames], peaks[channels]={0};
    memset(out,0,frames*sizeof(*out));
    for(int i=0;i<frames;i++){
        audio.airflow+=(fan-audio.airflow)*.001f;
        air[i]=audio.airflow;
    }
    Bank *solo=&audio.banks[0];
    Input single={on&&!mix?selected:-1,audio.load*.01f,1,0};
    bool busy=mixBank(solo,single,false,air,out,NULL);
    bool linked=audio.linked;
    Input rows[channels];
    for(int i=0;i<channels;i++){
        Channel *ch=&audio.strip[i];
        rows[i]=(Input){on && mix && ch->enabled?ch->model:-1,ch->activity*.01f,ch->volume*.01f,ch->pan*.01f};
    }
    if(linked && on && mix) advanceJobs(&audio.jobs,audio.banks+1,rows);
    else if(audio.jobs.number) audio.jobs=(Jobs){.rng=audio.jobs.rng};
    for(int i=0;i<channels;i++){
        if(linked && i+1!=audio.jobs.active) rows[i].load=0;
        Bank *bank=&audio.banks[i+1];
        bank->machines[2].sparse=!linked;
        busy|=mixBank(bank,rows[i],linked,air,out,&peaks[i]);
    }
    audio.quiet=false;
    int click=atomic_exchange(&audio.click,0);
    if(click) control_trigger(&audio.control,click);
    if(busy || audio.control.remaining) audio.tail=4;
    else if(audio.tail) audio.tail--;
    for(int i=0;i<frames;i++){
        audio.level+=(volume-audio.level)*.002f;
        if(audio.level<.000001f) audio.level=0;
        float fx=audio.control.remaining?control_sample(&audio.control):0;
        fx*=fminf(1,audio.level*2.8f);
        float left=out[i].left*audio.level*1.45f+fx;
        float right=out[i].right*audio.level*1.45f+fx;
        out[i].left=left/sqrtf(1+left*left);
        out[i].right=right/sqrtf(1+right*right);
    }
    if(os_unfair_lock_trylock(&audio.lock)){
        if(!mix)for(int i=0;i<frames;i++) audio.scope.wave[i]=out[i].left;
        audio.scope.jobNumber=audio.jobs.number;
        audio.scope.jobRow=audio.jobs.active;
        audio.scope.jobModel=audio.jobs.model;
        memcpy(audio.scope.peaks,peaks,sizeof peaks);
        audio.scope.energy=selected<2?drive_meter(&solo->drives[selected]):machine_meter(&solo->machines[selected-2]);
        audio.scope.speed=solo->speed[selected];
        audio.scope.carriage=printer_position(&solo->machines[2]);
        audio.scope.model=selected;
        os_unfair_lock_unlock(&audio.lock);
    }
    audio.quiet=!on && !audio.tail;
}

static OSStatus enqueue(AudioQueueRef queue, AudioQueueBufferRef buffer){
    render(buffer->mAudioData);
    buffer->mAudioDataByteSize=frames*sizeof(Stereo);
    return AudioQueueEnqueueBuffer(queue,buffer,0,NULL);
}

static void refill(void *data, AudioQueueRef queue, AudioQueueBufferRef buffer){
    if(enqueue(queue,buffer)) audio.queueError=true;
    else audio.refilled=true;
}

static void disposeQueue(void){
    if(audio.queue) AudioQueueDispose(audio.queue,true);
    audio.queue=NULL;
    audio.queueError=false;
    audio.refilled=false;
}

static inline void shutdownAudio(void){
    audio.playing=false;
    disposeQueue();
    audio.quiet=true;
    audio.click=0;
    for(int i=0;i<=channels;i++){
        memset(audio.banks[i].gain,0,sizeof audio.banks[i].gain);
        memset(audio.banks[i].speed,0,sizeof audio.banks[i].speed);
    }
    audio.jobs=(Jobs){.rng=audio.jobs.rng};
    audio.control.remaining=0;
    audio.tail=0;
}

static inline bool ensureAudio(void){
    if(audio.queue) return true;
    audio.level=audio.volume*.01f;
    AudioStreamBasicDescription format={48000,kAudioFormatLinearPCM,kAudioFormatFlagsNativeFloatPacked,sizeof(Stereo),1,sizeof(Stereo),2,32,0};
    if(AudioQueueNewOutput(&format,refill,NULL,NULL,NULL,0,&audio.queue)) goto fail;
    for(int i=0;i<3;i++){
        AudioQueueBufferRef b;
        if(AudioQueueAllocateBuffer(audio.queue,frames*sizeof(Stereo),&b)) goto fail;
        if(enqueue(audio.queue,b)) goto fail;
    }
    if(!AudioQueueStart(audio.queue,NULL)) return true;
fail:
    disposeQueue();
    audio.click=0;
    return false;
}
