// The script thread must not touch the Classic font interface at boot.
// Require 3 seconds of continuous presentation and at least 30 callbacks.
// Reset after a presentation gap, including a paused or rebuilt swap chain.
static _Atomic uint64_t lastPresent;
static _Atomic bool presentStable;
static void observePresent(uint64_t now){
    static uint64_t since;
    static unsigned frames;
    uint64_t prev=atomic_load(&lastPresent);
    if(!prev||now<prev||now-prev>=500){
        since=now;frames=0;atomic_store(&presentStable,false);
    }
    if(frames<30)frames++;
    atomic_store(&lastPresent,now);
    if(frames>=30&&now-since>=3000)atomic_store(&presentStable,true);
}
static bool presentReady(uint64_t now){
    if(!atomic_load(&presentStable))return false;
    uint64_t seen=atomic_load(&lastPresent);
    return seen&&(now<=seen||now-seen<500);
}
