// VISE forwards the runner's normalized right-stick input. Consume mouse
// travel once per pad update. Never consume Windows mouse messages.

static _Atomic unsigned aimEpoch;
// The pad callback owns its history. Other threads only invalidate it.
typedef struct {float x,y;uint64_t at;unsigned epoch;} AimHistory;
static void smoothPool(AimHistory *history,unsigned epoch,uint64_t now,float *x,float *y){
    float dot=*x*history->x+*y*history->y;
    uint64_t dt=now-history->at;
    if(history->epoch==epoch&&dt>0&&dt<80&&dot>0){
        // Low-pass small fluctuations, with immediate stops and reversals.
        float old=fminf(.52f,expf(-(float)dt/23.f));
        float size=hypotf(*x,*y);
        if(size>.94f)old*=fmaxf(0,(1-size)/.06f);
        *x+=old*(history->x-*x);
        *y+=old*(history->y-*y);
    }
    *history=(AimHistory){*x,*y,now,epoch};
}
static uint64_t strokeUntil;
static bool strokeLocked;
static bool strokeInput(bool placement){
    return !placement&&(key(1)||key(backKey)||key(forwardKey));
}
static _Atomic uint64_t navPulse;
static bool radioHeld(void){return key(37)||key('Q');}
static void *rightNext;
static vise_handle_t rightHandle;
static bool rightInstalled,sportsDisabled,spinWasDown;
static _Atomic uint64_t aimCommand;
static _Atomic uint64_t lastAimMove;
static void cancelAim(void){
    atomic_store(&aimCommand,0);
    atomic_fetch_add(&aimEpoch,1);

    atomic_store(&lastAimMove,0);
    atomic_store(&poolDX,0);atomic_store(&poolDY,0);
}
static void armAim(uint64_t now,bool spin){
    if(placing){cancelAim();return;}
    unsigned flags=poolAim|(aimFloor<<8)|(poolInvert?1u<<16:0)|(spin?1u<<17:0)|(golfLive?1u<<18:0)|(placing?1u<<19:0)|(strokeLocked?1u<<20:0);
    atomic_store(&aimCommand,(now<<24)|flags);
}
static void VISE_CALL rightInput(void *pad,float x,float y){
    if(atomic_load(&disabled)){((StickFn)rightNext)(pad,x,y);return;}
    // Camera suppression expires independently of held fire/aim buttons.
    if(atomic_load(&blockPanelTriggers)){
        uint64_t until=atomic_load(&panelLookUntil);
        if(until&&GetTickCount64()<until&&!atomic_load(&windowLost)&&focused()){
            ((StickFn)rightNext)(pad,0,0);
        }else ((StickFn)rightNext)(pad,x,y);
        return;
    }
    static _Thread_local AimHistory history;
    static _Thread_local uint64_t lastSample;
    static _Thread_local unsigned sampleEpoch;
    unsigned epoch=atomic_load(&aimEpoch);
    if(epoch!=sampleEpoch){lastSample=0;history=(AimHistory){0};sampleEpoch=epoch;}
    float nativeX=x,nativeY=y;
    uint64_t cmd=atomic_load(&aimCommand);
    if(cmd&&((cmd&(1u<<18))||key(2))&&!atomic_load(&windowLost)&&atomic_load(&poolCapture)){
        uint64_t now=GetTickCount64();
        if(now-(cmd>>24)<=125&&focused()&&!atomic_load(&blockPanelTriggers)){
            uint64_t prev=lastSample;lastSample=now;
            bool pool=!(cmd&(1u<<18));

            if((cmd&(1u<<17))||(!(cmd&(1u<<18))&&key(spinKey))){
                history=(AimHistory){0};x=y=0;
            }else if(pool&&((cmd&(1u<<20))||strokeInput((cmd&(1u<<19))!=0))){
                atomic_exchange(&poolDX,0);atomic_exchange(&poolDY,0);
                history=(AimHistory){0};x=y=0;
            }else{
                // Without a new mouse sample preserve the runner axes.
                float dx=(float)atomic_exchange(&poolDX,0);
                float dy=(float)atomic_exchange(&poolDY,0);
                if(cmd&(1u<<16))dy=-dy;
                float len=hypotf(dx,dy);
                if(!pool||len==0)history=(AimHistory){0};
                if(len>0){
                    float ms=prev&&now>prev&&now-prev<100?(float)(now-prev):24.f;
                    float sensitivity=(cmd&255)*.01f;
                    float floor=((cmd>>8)&255)*.01f;
                    // No minimum travel or delayed key pulses. Soft saturation
                    // preserves fine movement while keeping fast sweeps bounded.
                    bool golf=(cmd&(1u<<18))!=0;
                    float rate=len/fmaxf(6.f,ms);
                    float speed=rate*(golf?2.1f:18.9f)*sensitivity;
                    float response=speed/hypotf(1,speed);
                    // Reach a real full stick without exceeding its valid range.
                    if(!golf)response=fminf(1,response*1.031f);
                    float magnitude=floor+(1-floor)*response;
                    x=dx/len*magnitude;y=dy/len*magnitude;
                    if(pool)smoothPool(&history,epoch,now,&x,&y);
                    atomic_store(&lastAimMove,now);
                }
            }
        }
    }
    if(epoch!=atomic_load(&aimEpoch)||!atomic_load(&poolCapture)){
        x=nativeX;y=nativeY;
    }
    // The runner sends LookUp / LookDown as inverted right-stick Y.
    // No desktop events, X changes or remembered camera deltas.
    uint64_t pulse=atomic_load(&navPulse);
    if((pulse&16)&&GetTickCount64()<(pulse>>8)&&
       ((pulse&32)?key(37):radioHeld())&&!atomic_load(&windowLost)&&
       !atomic_load(&blockPanelTriggers)&&!atomic_load(&poolCapture)&&focused())
        y=(pulse&15)==12?-1.f:1.f;
    ((StickFn)rightNext)(pad,x,y);
}
