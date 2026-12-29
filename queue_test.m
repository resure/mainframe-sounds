#include <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>

static atomic_bool offline;
static OSStatus testEnqueue(AudioQueueRef q,AudioQueueBufferRef b,UInt32 n,const AudioStreamPacketDescription *packets){
    if(offline)return kAudioQueueErr_InvalidDevice;
    return AudioQueueEnqueueBuffer(q,b,n,packets);
}

#define AudioQueueEnqueueBuffer testEnqueue
#define main panelMain
#include "main.m"
#undef main
#undef AudioQueueEnqueueBuffer

static void runFor(double seconds){
    [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:seconds]];
}

static bool running(void){
    UInt32 active=0, size=sizeof active;
    return audio.playing && audio.queue &&
        !AudioQueueGetProperty(audio.queue,kAudioQueueProperty_IsRunning,&active,&size) && active;
}

static const char *exerciseQueue(Panel *panel){
    audio.volume=0;
    [panel toggle];
    runFor(.5);
    if(!running())return "Could not start muted playback";
    if(AudioQueueStop(audio.queue,true))return "Could not stop the active Core Audio queue";
    runFor(1.5);
    if(!running())return "Playback failed to recover with the panel hidden";
    [panel toggle];
    runFor(1);
    if(audio.playing || audio.queue)return "Stop left the recovered queue open";
    [panel toggle];
    runFor(.5);
    if(!running())return "Playback failed to restart";
    offline=true;
    runFor(.6);
    if(audio.queue || !audio.playing)return "Failed to discard a rejected audio queue";
    offline=false;
    runFor(1.6);
    if(!running())return "Queue did not resume after the outage";
    offline=true;
    runFor(.6);
    [panel toggle];
    offline=false;
    runFor(1.5);
    if(audio.playing || audio.queue)return "Playback restarted after cancellation";
    return NULL;
}

int main(void){
    @autoreleasepool {
        [NSApplication sharedApplication];
        Panel *panel=[[Panel alloc] initWithFrame:R(0,0,800,536)];
        const char *error=exerciseQueue(panel);
        shutdownAudio();
        if(error){
            fprintf(stderr,"%s\n",error);
            return 1;
        }
        puts("Muted Core Audio recovery, restart, enqueue failure and cancellation OK");
    }
    return 0;
}
