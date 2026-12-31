
// Both physical triggers must previously have been held together. Never
// begin a release just because a menu opened or the wheel moved.
static uint64_t controlsId,gymThreads;
static bool gymLive,gymOwned,gymChecked,gymHeld;
static uint64_t gymLast,gymUntil,gymSaveAt;
static float releaseTravel;
static bool requireRelease;
static unsigned gymPressure;
static bool gymProbe(uint64_t id,unsigned n,uint64_t a,uint64_t b,int *out){
    if(!id)return false;
    vise_native_ctx_v1 c={.size=sizeof c,.arg_count=n,.args={a,b}};
    if(h->invoke_native(h->ctx,id,&c)!=VISE_OK)return false;
    *out=(int32_t)c.returns[0];return true;
}
static bool scriptRunning(void){
    int threads=0;
    return gymProbe(gymThreads,1,0x047430EA,0,&threads)&&threads>0;
}
static bool gymDetected(bool script){
    int attack=0,lt=0,rt=0,quit=0;
    if(!gymProbe(controlsId,2,0,0x07CE1E61,&attack))return script;
    if(attack)return false;
    if(script)return true;
    return gymProbe(controlsId,2,0,0x2B314A1E,&lt)&&lt&&
           gymProbe(controlsId,2,0,0x26E9CD17,&rt)&&rt&&
           gymProbe(controlsId,2,0,0xE9094BA0,&quit)&&quit;
}

static uint64_t rerackedUntil,exerciseUntil;
static void gymCancel(void){
    exerciseUntil=0;gymLive=gymHeld=gymOwned=false;
    gymPressure=0;releaseTravel=0;gymUntil=0;
}
static void gymExit(uint64_t now){
    gymCancel();gymManual=false;manualUntil=0;
    rerackedUntil=now+1200;
    requireRelease=key(1)||key(2);
    note("GK1000: Gym exited");
}
static void gymEvents(uint64_t now){
    if(atomic_load(&gymEvent)){
        unsigned event=atomic_exchange(&gymEvent,0);
        if(event==GYM_START){
            note("Gentle Gym: exercise started");
            if(gymAllowed&&gymAuto&&!disabled&&(!sharedZ||masterOn)){
                exerciseUntil=now+30000;rerackedUntil=0;requireRelease=false;
            }
        }else{
            note(event==GYM_EXIT?"Gentle Gym: gym exited":"Gentle Gym: exercise result");
            if(gymLive||gymManual||exerciseUntil)gymExit(now);
        }
    }
    if(exerciseUntil&&(now>=exerciseUntil||!gymAllowed||!gymAuto||disabled||
       (sharedZ&&!masterOn)||!focused()||opened||key('R')||key(27)||key(9)||
       key(forwardKey)||key(backKey)||key(leftMove)||key(rightKey))){
        if(gymLive)gymExit(now);
        exerciseUntil=0;
    }
}
static bool gymInput(enum Screen ui,uint64_t now,bool zPress){
    bool both=key(1)&&key(2);
    if(requireRelease&&!key(1)&&!key(2))requireRelease=false;
    if((ui!=WORLD&&ui!=MODAL)||key(9)||key('R')||key(forwardKey)||key(backKey)||
       key(leftMove)||key(rightKey)||key(32)||key('F')){
        if(gymLive||gymManual)gymExit(now);
        return false;
    }
    if(requireRelease||(!gymManual&&!zPress&&(!gymAuto||now<rerackedUntil)))return false;
    if(gymLive&&!both&&!gymHeld&&now>=gymUntil){
        gymExit(now);return false;
    }
    bool confirmed=exerciseUntil>now;
    if(!confirmed||!gymLive||(!gymHeld&&both)){
    int riding=0;
    vise_native_ctx_v1 player={.size=sizeof player};
    if(h->invoke_native(h->ctx,ped,&player)!=VISE_OK||
       !(player.returns[0]||player.returns[1])||
       !gymProbe(vehicle,5,player.returns[0],player.returns[1],&riding)||riding){
        exerciseUntil=0;gymManual=false;return false;
    }
    }
    bool shortcut=!gymLive&&zPress&&both;
    bool script=!confirmed&&!gymManual&&scriptRunning();
    bool native=confirmed||(!gymManual&&(both||gymLive)&&gymDetected(script));
    if(!native&&!gymManual&&(shortcut||(script&&zPress))){
        gymManual=true;manualUntil=now+12000;
    }
    if(!gymManual&&!native)return false;
    if(!gymLive){
        note(confirmed?"Gentle Gym: exercise active":gymManual?"GK1000: Gentle Gym manual":"GK1000: Gentle Gym controls");
        gymLive=true;gymLast=now;releaseTravel=0;gymUntil=now+12000;
        controls((Input){0},false,false,false,0);
    }

    cancelGesture();locked=false;offText=NULL;feedback=NONE;
    gymChecked=consumed=true;
    if(wheelNotches){
        int level=gymLevel+wheelNotches*gymStep;
        gymLevel=level<10?10:level>100?100:level;
        gymSaveAt=now+650;
    }
    // Integrate release speed starting on the first button-up sample.
    // Both channels have the same pressure. No intermediate hold.
    if(both){
        if(confirmed)exerciseUntil=now+30000;
        gymHeld=true;releaseTravel=0;
        gymUntil=now+12000;
        if(gymManual)manualUntil=gymUntil;
    }else if(gymHeld){
        uint64_t dt=now-gymLast;
        if(gymLevel>=100)releaseTravel=1;
        else releaseTravel=fminf(1,releaseTravel+dt*gymLevel/(400.f*(100-gymLevel)));
        if(releaseTravel>=1){
            gymHeld=false;gymUntil=now+6000;
            if(gymManual)manualUntil=gymUntil;
        }
    }
    gymLast=now;
    float t=releaseTravel;
    if(gymSmooth)t=t*t*(3-2*t);
    gymPressure=gymHeld?(unsigned)(100*(1-t)+.5f):0;
    if(gymHeld&&!both&&gymPressure==100)gymPressure=99;
    gymOwned=gymHeld;
    // Scale the bright overlay to the chosen level, leaving trigger output untouched.
    gymHUD((gymLevel*gymPressure+50)/100,now);
    return true;
}
