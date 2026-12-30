#include <stdlib.h>
#include <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>
#include <os/lock.h>
#include "drives.h"
#include "machines.h"
#include "cards.h"
#include "relays.h"
#include "controls.h"
#include "fan.h"

enum { winchester, scsiDrive, mainframe, tapeUnit, dotMatrix, cardReader, relayComputer, count };
enum { frames = 1024, channels = count };
static const int slotModel[channels]={mainframe,winchester,scsiDrive,dotMatrix,tapeUnit,cardReader,relayComputer};

static int slotForModel(int model){
    for(int i=0;i<channels;i++)if(slotModel[i]==model)return i;
    return -1;
}

typedef struct {
    int model;
    float energy, speed, position;
    uint32_t contacts;
    bool busy;
} Motion;

typedef struct {
    float peaks[channels];
    Motion motion[channels];
    int jobNumber;
    unsigned jobRows;
} Scope;

typedef struct {
    atomic_int activity, volume;
    atomic_bool enabled;
    atomic_int pan, frequency;
} Channel;

typedef struct {
    union {
        Drive drive;
        Machine machine;
        CardReader reader;
        RelayComputer relays;
    };
    Fan fan;
    float gain, speed, level, activity, pan;
} Bank;

typedef struct { float left, right; } Stereo;
#include "jobs.h"

static struct {
    AudioQueueRef queue;
    atomic_int solo, volume, fan, click, intensity;
    atomic_bool playing, quiet, linked, queueError, refilled;
    os_unfair_lock lock;
    Scope scope;
    Channel strip[channels];
    Bank banks[channels];
    ControlSound control;
    Jobs jobs;
    int tail;
    float level, airflow;
} audio = {
    .fan=18,.volume=35,.intensity=50,.quiet=true,.linked=true,.lock=OS_UNFAIR_LOCK_INIT,
    .strip={{65,94,true,0,100},{42,62,true,-55,85},{26,48,true,55,65},{10,56,true,26,10},
            {38,65,false,-26,30},{44,68,true,-36,60},{58,72,true,36,70}}
};

static void seedBanks(void){
    audio.jobs.rng=arc4random();
    for(int i=0;i<channels;i++){
        Bank *bank=&audio.banks[i];
        int model=slotModel[i];
        uint32_t seed=arc4random()|1u;
        bank->fan.rng=seed*0x9e3779b9u;
        if(model==cardReader)bank->reader.rng=seed;
        else if(model==relayComputer)bank->relays.rng=seed;
        else if(model<mainframe)bank->drive.rng=seed;
        else bank->machine.rng=seed;
    }
}

static Motion motion(Bank *bank,int model){
    if(model<0)return (Motion){.model=-1};
    Motion state={.model=model,.speed=bank->speed,.busy=workInProgress(bank,model)};
    if(model==cardReader){
        state.position=bank->reader.position;
        state.energy=bank->reader.meter;
    }else if(model==relayComputer){
        state.contacts=bank->relays.contacts;
        state.energy=bank->relays.meter;
    }else if(model<mainframe){
        state.position=bank->drive.position;
        state.energy=drive_meter(&bank->drive);
    }else{
        state.energy=machine_meter(&bank->machine);
        if(model==dotMatrix)state.position=printer_position(&bank->machine);
    }
    return state;
}

static float sourceSample(Bank *bank,int model,float activity,float air){
    static const float ventilation[count]={.80f,.80f,1.f,.64f,.35f,.11f,.08f};
    float speed=bank->speed,work;
    if(model==cardReader)work=card_sample(&bank->reader,activity,speed);
    else if(model==relayComputer)work=relay_sample(&bank->relays,activity,speed);
    else if(model<mainframe)work=drive_sample(&bank->drive,model,activity,speed);
    else work=machine_sample(&bank->machine,model,activity,speed);
    return air>0?work+air*speed*ventilation[model]*fan_sample(&bank->fan):work;
}

static bool mixBank(int row,Input input,bool working,const float *air,Stereo *out,float *peak){
    int model=slotModel[row];
    Bank *bank=&audio.banks[row];
    bool enabled=input.model>=0;
    if(bank->gain<=0){
        if(!enabled)return false;
        bank->pan=input.pan;
    }
    bank->activity=input.load;
    float panStep=(input.pan-bank->pan)/frames;
    float acceleration=enabled?1.f/(model<mainframe?144000:48000):-1.f/24000;
    for(int i=0;i<frames;i++){
        bank->level+=(input.level-bank->level)*.002f;
        if(bank->level<.000001f)bank->level=0;
        bank->gain=fminf(1,fmaxf(0,bank->gain+(enabled?1.f/6000:-1.f/9600)));
        bank->speed=fminf(1,fmaxf(0,bank->speed+acceleration));
        if(!bank->gain){
            bank->speed=0;
            break;
        }
        float sample=sourceSample(bank,model,working?bank->activity:0,air[i]);
        if(working && !workInProgress(bank,model))working=false;
        float v=sample*bank->gain*bank->level;
        *peak=fmaxf(*peak,fabsf(v));
        float pan=bank->pan+panStep*(i+1);
        out[i].left+=v*sqrtf(fmaxf(0,1-pan));
        out[i].right+=v*sqrtf(fmaxf(0,1+pan));
    }
    bank->pan=input.pan;
    return true;
}

static void render(Stereo *out) {
    int solo=audio.solo;
    bool on=audio.playing,linked=audio.linked && !solo;
    float volume=audio.volume*.01f, fan=audio.fan*.01f;
    fan*=.11f+.32f*fan;
    float air[frames], peaks[channels]={0};
    memset(out,0,frames*sizeof(*out));
    for(int i=0;i<frames;i++){
        audio.airflow+=(fan-audio.airflow)*.001f;
        if(audio.airflow<.000001f)audio.airflow=0;
        air[i]=audio.airflow;
    }
    bool busy=false;
    Input rows[channels];
    for(int i=0;i<channels;i++){
        Channel *ch=&audio.strip[i];
        bool enabled=solo?solo==i+1:ch->enabled;
        rows[i]=(Input){on && enabled?slotModel[i]:-1,ch->activity*.01f,ch->volume*.01f,
                        ch->pan*.01f,ch->frequency*.01f};
    }
    unsigned running=scheduleWork(&audio.jobs,audio.banks,rows,linked,audio.intensity*.01f);
    for(int i=0;i<channels;i++){
        busy|=mixBank(i,rows[i],running&(1u<<i),air,out,&peaks[i]);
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
        audio.scope.jobNumber=audio.jobs.number;
        audio.scope.jobRows=linked?running:0;
        memcpy(audio.scope.peaks,peaks,sizeof peaks);
        for(int i=0;i<channels;i++)audio.scope.motion[i]=motion(&audio.banks[i],rows[i].model);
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
    for(int i=0;i<channels;i++){
        audio.banks[i].gain=audio.banks[i].speed=0;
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
