// Select a stroke pattern in the regular input tick. No synthetic Windows
// events, timers or extra input threads. Buttons expire with rideCommand.
#include "kayak_actions.h"
static bool paddle(Pair ride,uint64_t now,bool reset,bool world){
    static uint64_t since,speedVector;
    static bool tried,stopping;
    static int lastMode;
    if(wheelNotches||(reset&&middleReset)){
        kayakGear=reset&&middleReset?1:(int)fminf(3,fmaxf(0,kayakGear+wheelNotches));
        cycleShown=now;extraSave=now+650;
    }
    bool space=key(32),reverse=!space&&key(backKey);
    bool strafe=!space&&key(kayakShift?16:17);
    bool forward=!space&&!reverse&&key(forwardKey);
    bool boost=forward&&!strafe&&key(kayakShift?17:16);
    int gear=boost?3:kayakGear;
    int state=space?5:reverse?6:strafe?7:boost?8:gear;
    int mode=forward?(strafe?1:gear):-1;
    bool fresh=!kayakLive||state!=cycleState||mode!=lastMode;
    if(!kayakLive||mode!=lastMode){since=now;lastMode=mode;}
    if(!kayakLive||state!=cycleState)cycleShown=now;
    if(!kayakLive)note("Gentle Kayak: paddle controls active");
    if(!space)stopping=false;
    else if(!kayakLive||cycleState!=5)stopping=true;
    if(stopping){
        if(!tried){tried=true;resolve("ENTITY::GET_ENTITY_SPEED_VECTOR",&speedVector);}
        Pair vector={0};float local[4]={0};
        if(cycleRead(speedVector,ride,3,1,&vector))memcpy(local,&vector,sizeof local);
        // LT also reverses. Once slow, stay neutral until Space is released.
        if(!isfinite(local[1])||local[1]<.85f||local[1]>100)stopping=false;
    }
    unsigned cmd=WATER_RIDE|(strafe?K_STRAFE:0)|
                 (stopping?K_STOP:0)|(kayakShift?K_SWAP:0);
    uint64_t elapsed=now-since;
    unsigned power=mode==0?(unsigned)kayakSlowPressure:100;
    // Match the slight off-centre full throw seen in the controller trace.
    if(mode==1||mode==2)cmd|=K_FULL;
    if(mode>=2){
        unsigned period=mode==2?kayakInterval*11/4:kayakInterval;
        if(elapsed%period<(unsigned)kayakInterval/2)cmd|=K_TAP;
    }
    bool direct=world&&kayakNative&&forward&&!strafe&&!boost&&(gear==1||gear==2)&&
        !opened&&!closeGuard&&!meter&&!poolLive&&!gymLive&&!quickVisible&&!focusLost&&
        !key(9)&&!atomic_load(&windowLost)&&!atomic_load(&blockPanelTriggers)&&focused();
    kayakActionTick(now,direct,fresh);
    kayakLive=cycleLive=cycleTicked=consumed=true;cycleState=state;
    context=2;active=false;feedback=NONE;bypassed=false;ramp.running=false;
    atomic_store(&cycleCommand,(now<<16)|cmd|power);
#ifndef TEST
    int base=hudBottom;
    if((!space||stopping)&&now-cycleShown<(unsigned)fadeMs){
        const char *label=space?"Brake":reverse?"Reverse":strafe?"Strafe":gearNames[gear];
        char b[64];snprintf(b,sizeof b,"GENTLE KAYAK   %s",label);
        gauge(b,space?0:reverse||strafe?100:(gear+1)*100/4,9,
            opacity*.01f*fminf(1,(fadeMs-(now-cycleShown))/300.f),now);
        hudBottom-=hudPitch(9);
    }
    render((Input){.vehicle=true},now);hudBottom=base;
#endif
    return true;
}
