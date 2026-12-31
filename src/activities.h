// Optional query failures should leave the ordinary movement path intact.
static uint64_t swimId,planeId,heliId,boatId,rideId;
static bool optionalReady,poolPrev;
static uint64_t poolLast,poolIdle;
static float spinX,spinY;
static unsigned phase;
static bool pedFlag(uint64_t id,Pair p){
    int v=0;return gymProbe(id,2,p.lo,p.hi,&v)&&v!=0;
}
static void optionalNatives(void){
    if(optionalReady)return;
    optionalReady=true;
    resolve("PED::IS_PED_SWIMMING_UNDER_WATER",&swimId);
    resolve("PED::IS_PED_IN_ANY_PLANE",&planeId);
    resolve("PED::GET_VEHICLE_PED_IS_USING",&rideId);
    resolve("PED::IS_PED_IN_ANY_BOAT",&boatId);
    resolve("PED::IS_PED_IN_ANY_HELI",&heliId);
}
// Compare only at session start and input edges. A disabled attack
// control alone does not identify a pool table. Never auto-start.
static bool attackWasBlocked,shiftTap,shiftPrev;
static uint64_t shiftDownAt,placeUntil;
static bool poolAttackState(int *enabled){
    static bool tried;
    if(!controlsId&&!tried){
        tried=true;
        resolve("PAD::IS_CONTROL_ENABLED",&controlsId);
    }
    return gymProbe(controlsId,2,0,0x07CE1E61,enabled);
}
static unsigned cueRequested;
static void finishCue(void){
    unsigned delivered=atomic_exchange(&cueDelivered,0);
    if(cueRequested){
        char msg[112];
        snprintf(msg,sizeof msg,"GK1000: pool left request=%u callback=%u (spin 1, move 2, place 4)",
                 cueRequested,delivered);
        note(msg);
    }
    cueRequested=0;
}
static void releasePoolMouse(void){
    atomic_store(&poolCapture,false);
    atomic_store(&poolStick,0);
    finishCue();
    cancelAim();
    spinWasDown=strokeLocked=false;strokeUntil=0;spinX=spinY=0;
    phase=0;flushWheel();
}
static void poolOff(void){
    strokeUntil=0;strokeLocked=false;cancelAim();spinWasDown=false;
    if(poolLive){finishCue();note("GK1000: pool off");}
    atomic_store(&poolCapture,false);atomic_store(&poolStick,0);
    atomic_store(&poolDX,0);atomic_store(&poolDY,0);
    poolLive=golfLive=false;spinX=spinY=0;
    placing=autoPlace=shiftTap=false;shiftPrev=key(16);phase=0;
}
static void unitDisk(float *x,float *y){
    float r=hypotf(*x,*y);
    if(r>1){*x/=r;*y/=r;}
}
static bool poolInput(enum Screen ui,uint64_t now,bool toggle,bool reset){
    if(!sportsAllowed||sportsDisabled||(!poolLive&&!toggle))return false;
    if((ui!=WORLD&&ui!=MODAL)||key(9)||gymManual||gymLive)return false;
    static bool startedModal;
    if(poolLive&&(now>=poolIdle||(golfLive&&startedModal&&ui!=MODAL)))return false;
    Pair p,v;
    if(!call(ped,0,0,0,0,&p)||!(p.lo||p.hi)||!call(vehicle,5,p.lo,p.hi,0,&v)||v.lo)return false;
    if(!poolLive){
        startedModal=ui==MODAL;
        int attack=0;
        attackWasBlocked=!key(16)&&poolAttackState(&attack)&&!attack;
        golfLive=key(16);placing=autoPlace=shiftTap=false;shiftPrev=key(16);
        bypassed=airborne=false;poolLive=true;poolIdle=now+(golfLive?30000:180000);poolLast=now;
        cancelGesture();locked=false;offText=NULL;clearSteer();
        controls((Input){0},false,false,false,0);
        atomic_store(&poolDX,0);atomic_store(&poolDY,0);
        flushWheel();
    }
    consumed=true;
    float dt=fmaxf(4,fminf(100,(float)(now-poolLast)));poolLast=now;
    // Recognise a standalone tap on release. Shift+P is handled earlier.
    // Sprinting, aim modifiers and chords cannot start automatic placement.
    bool shift=key(16);
    if(shift&&!shiftPrev){shiftDownAt=now;shiftTap=!golfLive;}
    shiftPrev=shift;
    bool confirm=key(1)||key(2)||key(13)||key(32);
    if(shiftTap&&(confirm||key(poolKey)||key(17)||key(18)||key(spinKey)||
        now-shiftDownAt>450||(shift&&(key(forwardKey)||key(backKey)||key(leftMove)||key(rightKey)))))
        shiftTap=false;
    bool tap=shiftTap&&!shift;
    if(!shift)shiftTap=false;
    bool entering=!placing&&(tap||(!poolCapture&&key(2)));
    if(!golfLive&&entering&&ui==WORLD&&attackWasBlocked){
        int attack=0;
        if(poolAttackState(&attack)&&attack){
            note("GK1000: pool exit, world attack restored");
            poolOff();consumed=false;
            return false;
        }
    }
    poolTicked=true;
    if((tap&&(!placing||autoPlace))||(autoPlace&&(confirm||now>=placeUntil))){
        releasePoolMouse();
        placing=autoPlace=!placing;
        placeUntil=now+30000;
        if(placing)poolIdle=now+180000;
        note(placing?"GK1000: pool placement tap":"GK1000: pool placement ended");
        dt=0;
    }
    if(placing){
        int dx=key(rightKey)-key(leftMove),dy=key(backKey)-key(forwardKey);
        if(dx||dy){cueRequested|=CUE_PLACE;placeUntil=now+30000;}
        if(dx&&!dy)phase^=1;
        if(dy&&!dx)phase^=2;
        atomic_store(&poolStick,(now<<32)|0x8000u|(phase<<8)|(unsigned)axisAssist|
            ((uint32_t)poolPlace<<16)|(1u<<25));
#ifndef TEST
        poolHUD(false,0,0,false,now);
#endif
        return true;
    }
    if(!golfLive&&!key(2)){
        // No synthetic stick, spin, shot lock, HUD or wheel adjustment while walking.
        if(atomic_load(&poolCapture)||atomic_load(&poolStick)||cueRequested){
            bool aimed=atomic_load(&poolCapture);
            releasePoolMouse();
            if(aimed)poolIdle=now+180000;
        }
        // Walking is not evidence that the player is still at a table.
        // Let regular Gentle assists run while pool is merely armed.
        consumed=false;
        return false;
    }
    if(!atomic_load(&poolCapture)){
        dt=0;
        if(golfLive)poolIdle=now+30000;
        atomic_store(&poolDX,0);atomic_store(&poolDY,0);
    }
    bool spin=!golfLive&&key(spinKey);
    bool wasLocked=strokeLocked;
    if(golfLive||placing||spin||!poolKeys||!rightInstalled)strokeUntil=0;
    else if(strokeInput(false))strokeUntil=now+220;
    strokeLocked=now<strokeUntil;
    if(strokeLocked||(wasLocked&&!spin)){
        atomic_exchange(&poolDX,0);atomic_exchange(&poolDY,0);
    }
    atomic_store(&poolCapture,true);
    float dx=0,dy=0;
    if(spin){
        dx=(float)atomic_exchange(&poolDX,0);
        dy=(float)atomic_exchange(&poolDY,0);
    }
    int mx=key(rightKey)-key(leftMove),my=key(backKey)-key(forwardKey);

    if(golfLive){
        uint64_t movedAt=atomic_load(&lastAimMove);
        if(mx||my||wheelNotches||key(1)||key(2)||(movedAt&&now-movedAt<200))
            poolIdle=now+30000;
    }

    if(wheelNotches){
        poolAim=(int)fmaxf(1,fminf(100,poolAim+wheelNotches*4));
        extraSave=now+650;
    }
    if(golfLive){
        // Do not replace the left stick or capture the F button in golf.
        atomic_store(&poolStick,0);
    }else{
        float sx=mx,sy=my;unitDisk(&sx,&sy);
        if(reset)spinX=spinY=0;
        if(spin){
            cueRequested|=CUE_SPIN;
            if(!reset){
                spinX+=dx*poolSpin/6000.f+sx*dt*.0015f;
                spinY+=dy*poolSpin/6000.f;
                unitDisk(&spinX,&spinY);
            }
            sx=spinX;sy=spinY;
            uint32_t pair=(uint16_t)lroundf(sx*10000)|((uint32_t)(uint16_t)lroundf(sy*10000)<<16);
            atomic_store(&poolStick,((uint64_t)(uint32_t)now<<32)|pair);
        }else{
            if(mx||my)cueRequested|=CUE_MOVE;
            // Preserve full vertical cue strokes. Lateral taps need the same
            // alternating cross-axis input as explicit placement.
            unsigned cross=mx&&!my?(unsigned)axisAssist:0;
            // Stable across repeated pad reads within a single game tick.
            if(mx&&!my)phase^=1;
            if(my&&!mx)phase^=2;
            atomic_store(&poolStick,(now<<32)|0x8000u|(phase<<8)|cross|
                ((uint32_t)poolPlace<<16)|(1u<<24));
        }
    }
    bool aim=rightInstalled&&poolKeys;
#ifndef TEST
    // Let the runner keep its normal look input if observation failed.
    if(!mouseHook)aim=false;
#endif
    if(!aim)cancelAim();
    else{
        if(spinWasDown&&!spin){atomic_store(&poolDX,0);atomic_store(&poolDY,0);}
        armAim(now,spin);
    }
    spinWasDown=spin;
#ifndef TEST
    poolHUD(spin,spinX,spinY,aim,now);
#endif
    return true;
}
