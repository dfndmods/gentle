// Public VISE game-function API. Signatures from Darner and Tequila native
// engine.rs, PAD_SET_LEFT_STICK, PAD_SET_RIGHT_STICK and PAD_SET_TRIGGER for Scarlett 1.0.2.1.
#include <stdatomic.h>
#include <math.h>
typedef void (VISE_CALL *StickFn)(void*,float,float);
typedef void (VISE_CALL *TriggerFn)(void*,uint32_t,float,float,float);
#include "aim.h"
static unsigned footPace(void);
// Observe the runner's Shift release. Never press run for normal walking.
static _Atomic bool fastHeld;
static _Atomic uint64_t walkReleased,sprintUntil;
static void clearFast(void){
    atomic_store(&fastHeld,false);
    atomic_store(&walkReleased,0);atomic_store(&sprintUntil,0);
}
#include "cycle_pad.h"
static void *stickNext,*triggerNext;
static vise_handle_t stickHandle,triggerHandle;
static _Atomic uint64_t request;
static bool installed;
static void publish(uint64_t now,unsigned walk,unsigned gas,unsigned brake){
    static uint64_t entered;
    static float entryPressure;
    static unsigned entryGauge;
    uint64_t old=atomic_load(&request);
    if(!walk||(uint32_t)(now-(old>>32))>150)entered=0;
    uint64_t amounts=walk|(gas<<8)|(brake<<16);
    // Walking and vehicle triggers are mutually exclusive. Publish both
    // axes and the held mode together so wheel updates only change magnitude.
    if(walk){
        int dx=key(rightKey)-key(leftMove),dy=key(backKey)-key(forwardKey);
        bool shift=key(bypassKey);
        amounts=walk|((dx+1)<<8)|((dy+1)<<10)|((unsigned)shift<<12)|((unsigned)sprintPct<<16);
        // Only bridge a moving walk into a lower-pressure Shift pace.
        // Keep entry below the running threshold and cancel on a wheel change.
        if(!shift||(!dx&&!dy)||sprintPct>=RUN_START||sprintPct!=entryGauge)entered=0;
        if(shift&&(dx||dy)&&sprintPct<RUN_START&&(old&255)&&!(old&4096)&&
           ((old>>8)&15)!=5&&(uint32_t)(now-(old>>32))<=150){
            entryGauge=sprintPct;
            entryPressure=fminf(.80f,walkPressure(old&255));
            entered=entryPressure>sprintPressure(sprintPct)?now:0;
        }
        if(entered&&now-entered<850){
            float t=fmaxf(0.f,((float)(now-entered)-300.f)/550.f);
            float eased=t*t*(3.f-2.f*t);
            float start=entryPressure+(sprintPressure(sprintPct)-entryPressure)*eased;
            amounts|=(uint64_t)(start*255.f+.5f)<<24;
        }else entered=0;
    }
    if(!walk)clearFast();
    atomic_store(&request,amounts?((now<<32)|amounts):0);
}
static unsigned footPace(void){
    uint64_t q=atomic_load(&request);
    if(!(q&255)||(uint32_t)(GetTickCount64()-(q>>32))>150||
       atomic_load(&windowLost)||atomic_load(&blockPanelTriggers)||!focused())return 0;
    return (unsigned)q;
}
static unsigned level(unsigned n){
    uint64_t q=atomic_load(&request);
    if(q&255)return 0;
    unsigned amount=(q>>(n*8))&255;
    if(!amount||amount==100||(uint32_t)(GetTickCount64()-(q>>32))>150)return 0;
    return amount;
}
// Only a fresh cue-view command qualifies. Golf clears poolStick and
// placement has its own sentinel. Never consume OS keyboard events.
static bool editingTip(uint64_t cmd){
    return cmd && atomic_load(&poolCapture) && !atomic_load(&windowLost)
        && !((cmd&0xfc00)==0x8000 && (cmd&(1u<<25)))
        && (uint32_t)GetTickCount64()-(uint32_t)(cmd>>32)<=150
        && key(2) && key(spinKey) && focused();
}
static void VISE_CALL leftInput(void *pad,float x,float y){
    if(atomic_load(&disabled)){((StickFn)stickNext)(pad,x,y);return;}
    uint64_t cmd=atomic_load(&poolStick);
    // Placement has permission to adjust keyboard axes only.
    bool placeKeys=(cmd&0xfc00)==0x8000&&(cmd&(1u<<25));
    if(cmd&&!atomic_load(&windowLost)&&(placeKeys||(atomic_load(&poolCapture)&&key(2)))&&(uint32_t)GetTickCount64()-(uint32_t)(cmd>>32)<=150&&focused()&&!atomic_load(&blockPanelTriggers)){
        if((cmd&0xfc00)==0x8000){
            // Sample each direction independently even if the runner supplied
            // a zero or diagonal vector. The reserved sentinel cannot be spin.
            int dx=key(rightKey)-key(leftMove),dy=key(backKey)-key(forwardKey);
            if(placeKeys&&!key(rightKey)&&!key(leftMove)&&!key(backKey)&&!key(forwardKey)){
                ((StickFn)stickNext)(pad,x,y);return;
            }
            if(!placeKeys && key(spinKey))dy=0; // F pressed between script ticks
            float speed=((cmd>>16)&255)*.01f;
            if((cmd&(1u<<24))&&dy&&!dx)speed=1;
            if(dx&&dy)speed*=.70710678f;
            x=dx*speed;y=dy*speed;
            // Some placement screens ignore vectors with either axis zero.
            // Alternate equal cross-axis contributions on successive ticks.
            if((dx!=0)!=(dy!=0)){
                // 71 selects exactly the same two axes as real W+A etc.
                float cross=(cmd&255)==71?.70710678f:(cmd&255)*.01f;
                float main=sqrtf(1-cross*cross);
                if(dx){x*=main;y=speed*cross*((cmd&256)?1:-1);}
                else{y*=main;x=speed*cross*((cmd&512)?1:-1);}
            }
        }else{
            x=(int16_t)(cmd&65535)/10000.f;y=(int16_t)((cmd>>16)&65535)/10000.f;
        }
        ((StickFn)stickNext)(pad,x,y);return;
    }
    if(swimActive()){
        swimStick(&x,&y);
        ((StickFn)stickNext)(pad,x,y);return;
    }
    unsigned ride=rideCommand();
    if(ride){
        if(ride&WATER_RIDE){
            bool paddleHeld=pedalDown(ride);
            if(key(16)||key(17)||key(32)||key(forwardKey)||key(backKey))
                y=paddleHeld?((ride&255)==100?-1.f:-(float)(ride&255)*.01f):0.f;
            // Centre after the steering filter to avoid normalising Y below full deflection.
            x=steeringAxis(x);
            if(paddleHeld&&!key(leftMove)&&!key(rightKey))
                x=(ride&K_FULL)?-kayakTrim*.001f:0.f;
            ((StickFn)stickNext)(pad,x,y);return;
        }else if(key(forwardKey)||key(bypassKey)||brakeDown(ride))
            y=pedalDown(ride)?(key(bypassKey)?-1.f:-(float)(ride&255)*.01f):0.f;
        ((StickFn)stickNext)(pad,steeringAxis(x),y);return;
    }
    if(sailTurn()){
        int turn=key(rightKey)-key(leftMove);
        if(turn)x=(float)turn;
        if(key(16))y=0.f;
        ((StickFn)stickNext)(pad,x,y);return;
    }
    unsigned frame=footPace(),pace=frame&255;
    if(pace){
        int dx=(int)((frame>>8)&3)-1,dy=(int)((frame>>10)&3)-1;
        bool sprint=(frame&4096)!=0;
        float limit=sprint?sprintPressure((frame>>16)&255):walkPressure(pace);
        if(sprint){
            if(frame>>24)limit=fmaxf(limit,(frame>>24)/255.f);
            atomic_store(&sprintUntil,GetTickCount64()+100);
        }
        if(!sprint&&limit>.80f){
            uint64_t now=GetTickCount64(),released=atomic_load(&walkReleased);
            uint64_t until=atomic_load(&sprintUntil);
            if(now<until||(atomic_load(&fastHeld)&&until&&now<until+450))limit=.80f;
            else if(released){
                float t=fminf(1.f,fmaxf(0.f,((float)(now-released)-220.f)/120.f));
                limit=.80f+(limit-.80f)*t;
            }
        }
        // Use the keyboard vector for every pace, even when the runner
        // interleaves idle stick noise with the keyboard's full-scale packet.
        // Preserve an independently opposing physical input.
        if((dx||dy)&&!atomic_load(&poolStick)&&dx*x+dy*y>=-.05f){
            float gain=dx&&dy?limit*.70710678f:limit;
            x=dx*gain;y=dy*gain;
        }
    }
    if(atomic_load(&flightPitch)&&focused()){
        static _Atomic uint64_t pitchStart;
        static _Atomic int pitchDirection;
        int dir=key(17)-key(16);
        uint64_t now=GetTickCount64(),cmd=atomic_load(&stickCommand);
        if(atomic_exchange(&pitchDirection,dir)!=dir)atomic_store(&pitchStart,now);
        if(cmd&&now-(cmd>>8)<=150&&dir&&y!=0){
            float t=fminf(1,fmaxf(0,((float)(now-atomic_load(&pitchStart))-tapMs)/fullMs));
            float initial=(cmd&255)*.01f;
            y=copysignf(fminf(fabsf(y),initial+(1-initial)*t),y);
        }
    }
    x=steeringAxis(x);
    ((StickFn)stickNext)(pad,x,y);
}
static void VISE_CALL triggerInput(void *pad,uint32_t which,float pull,float rest,float end){
    if(atomic_load(&disabled)){((TriggerFn)triggerNext)(pad,which,pull,rest,end);return;}
    if(which<=1){
        unsigned n=which?1:2;
        unsigned pct=level(n),ride=rideCommand();
        // Trigger values 101..201 encode an absolute command, including zero.
        if(atomic_load(&blockPanelTriggers))pull=0;
        else if(pull>0 && editingTip(atomic_load(&poolStick)) && key(which?forwardKey:backKey) && !(which&&key(1)))pull=0;
        else if(ride){
            if(ride&WATER_RIDE){
                if(key(32))pull=!which&&(ride&K_STOP)?1.f:0.f;
                else if(key(backKey))pull=which?0.f:1.f;
                else if(key(forwardKey))pull=0.f;
            }else if(brakeDown(ride)){
                if(which)pull=(ride&BRAKE_RT)?1.f:0.f;
                else if(ride&BRAKE_LT)pull=1.f;
            }
            else if(which&&key(forwardKey))pull=0;
        }
        else if(pct>=101 && pct<=201){
            if(focused()){
                float value=(pct-101)*.01f;
                pull=value;
            }
        }else if(pct&&!driveBypassHeld()&&focused()&&pull>0&&pull<=1&&key(which?forwardKey:backKey)&&!key(which?backKey:forwardKey)){
            float cap=pct*.01f;
            if(pull>cap){pull=cap;}
        }
    }
    ((TriggerFn)triggerNext)(pad,which,pull,rest,end);
}
static bool validSize(bool darner,uint64_t size){
    return size==184995840||(!darner&&size==185020416);
}
static bool startPad(const vise_target_image_info_v1 *img){
#ifndef TEST
    bool darner=GetModuleHandleW(L"darner_native.dll")!=NULL;
    bool tequila=GetModuleHandleW(L"tequila_native.dll")!=NULL;
    if(darner==tequila || !validSize(darner,img->image_size)){
        note("GK1000: unknown or ambiguous runtime/image combination");return false;
    }
    note(darner?"GK1000: Darner Native":"GK1000: Tequila Native");
#endif
    int32_t ok=0;
    if(!img->build.data||img->build.len!=7||memcmp(img->build.data,"1.0.2.1",7)||
       (img->image_size!=184995840&&img->image_size!=185020416)||img->coff_timestamp!=0x6af783d4||!img->base_address||
       !h->register_hook||!h->unregister_hook||!h->query_capability||
       h->query_capability(h->ctx,view("hooks"),&ok)!=VISE_OK||!ok){
        note("GK1000: unsupported image or VISE hooks unavailable");return false;
    }
    vise_hook_desc_v1 d={.size=sizeof d,.target_rva=0x1FEC90,.original=&stickNext,.detour=(void*)leftInput};
    vise_status_t a=h->register_hook(h->ctx,&d,&stickHandle),b=VISE_ERR_UNAVAILABLE;
    if(a==VISE_OK){
        d.target_rva=0x439EEF0;d.original=&triggerNext;d.detour=(void*)triggerInput;
        b=h->register_hook(h->ctx,&d,&triggerHandle);
        if(b!=VISE_OK)h->unregister_hook(h->ctx,stickHandle);
    }
    if(a==VISE_OK&&b==VISE_OK){
        d.target_rva=0x439EEB0;d.original=&buttonNext;d.detour=(void*)cycleButton;
        buttonReady=h->register_hook(h->ctx,&d,&buttonHandle)==VISE_OK;
        note(buttonReady?"GK1000: cycle buttons ready":"GK1000: cycle buttons unavailable");
        d.target_rva=0x20CD2B0;d.original=&rightNext;d.detour=(void*)rightInput;
        rightInstalled=h->register_hook(h->ctx,&d,&rightHandle)==VISE_OK;
        note(rightInstalled?"GK1000: analogue look installed":"GK1000: right stick unavailable, native aiming retained");
    }
    return installed=a==VISE_OK&&b==VISE_OK;
}
