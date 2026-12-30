// Driver-only indicators. RB remapping is applied by cycle_pad.h.
static unsigned sigHeld,sigEdge,sigTap;
static bool sigChecked,sigChord;
static uint64_t sigAt,sigRideId,sigDriverId,sigSetId;
static Pair sigRide,sigPlayer,sigLast;
static unsigned sigLit,sigNext;
static void sigSample(void){
    unsigned held=sigEnabled==2?((key('Q')?1u:0u)|(key('E')?2u:0u)):
       sigEnabled==1?((sigLeft&&key(sigLeft)?1u:0u)|(sigRight&&key(sigRight)?2u:0u)):0;
    sigEdge=held&~sigHeld;
    sigHeld=held;
    if(held==3)sigChord=true;else if(!held)sigChord=false;
    if(!(held&2))atomic_store(&sigPassE,false);
    else if(sigChord)atomic_store(&sigPassE,true);
    sigChecked=false;
}
static bool sigDriver(Pair p,Pair *ride){
    Pair who={0};
    static bool resolved;
    if(!resolved){
        resolved=true;
        resolve("PED::GET_VEHICLE_PED_IS_USING",&sigRideId);
        resolve("VEHICLE::GET_DRIVER_OF_VEHICLE",&sigDriverId);
        resolve("VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS",&sigSetId);
    }
    if(cycleRideValid&&!disabled)*ride=lastRide;
    else if(!cycleRead(sigRideId,p,2,0,ride))return false;
    return sigSetId&&(ride->lo||ride->hi)&&
        cycleRead(sigDriverId,*ride,2,0,&who)&&sameRide(p,who);
}
static bool sigWrite(Pair ride,unsigned side,bool on){
    vise_native_ctx_v1 c={.size=sizeof c,.arg_count=4,
        .args={ride.lo,ride.hi,(side==1)^sigReverse,on}};
    return h->invoke_native(h->ctx,sigSetId,&c)==VISE_OK;
}
static void sigInput(Pair p,enum Screen ui,uint64_t now){
    if(sigEnabled==1&&!sigLit&&!sigNext&&!sigEdge&&!sigTap)return;
    if(sigTap==2&&sigHeld==2&&now-sigAt>(unsigned)sigMs)atomic_store(&sigPassE,true);
    if(!sigEnabled||ui!=WORLD||!guard||quickVisible||key(9)||key(37)||key(39)||
       key(18)||key(1)||key(2)||opened||closeGuard||meter||poolLive||gymLive||
       cycleLive||airborne||sigChord||focusLost)return;
    Pair ride;
    if(!sigDriver(p,&ride)){
        if(sigEdge)note("GK1000: indicator skipped, driver not confirmed");
        sigLit=sigNext=0;return;
    }
    sigChecked=true;
    atomic_store(&sigGate,sigEnabled==2?now+120:0);
    if(!sameRide(ride,sigLast)){sigLit=sigNext=0;sigLast=ride;}
    unsigned side=0;
    if(sigEnabled==2&&tauntHeld())sigTap=0;
    else if(sigTap){
        if((sigEnabled==2&&now-sigAt>(unsigned)sigMs)||!sameRide(sigPlayer,p)||!sameRide(ride,sigRide)||sigEdge)sigTap=0;
        else if(!sigHeld){side=sigTap;sigTap=0;}
    }else if(sigEdge){
        sigPlayer=p;sigRide=ride;sigAt=now;sigTap=sigEdge;
    }
    if(side){
        unsigned previous=sigNext?sigNext:sigLit;
        sigNext=0;
        if(previous){
            // Release both channels before starting the other side on
            // a subsequent update. No timer or background task.
            bool a=sigWrite(ride,previous,false);
            bool b=sigWrite(ride,3-previous,false);
            if(!a||!b){note("GK1000: indicator clear failed");return;}
            sigLit=0;
            if(side!=previous)sigNext=side;
            note(sigNext?"GK1000: switching indicators":"GK1000: indicators off");
            return;
        }
        sigNext=side;
    }
    if(sigNext){
        unsigned next=sigNext;sigNext=0;
        if(!sigWrite(ride,next,true)){note("GK1000: indicator write failed");return;}
        sigLit=next;
        note(next==1?"GK1000: indicator left":"GK1000: indicator right");
    }else if(sigLit&&!sigWrite(ride,sigLit,true)){
        sigLit=0;note("GK1000: indicator sustain failed");
    }
}
