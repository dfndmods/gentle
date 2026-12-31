// Public VISE game-function API. Signatures from Darner and Tequila native
// engine.rs, PAD_SET_LEFT_STICK, PAD_SET_RIGHT_STICK and PAD_SET_TRIGGER for Scarlett 1.0.2.1.
#include <stdatomic.h>
#include <math.h>
typedef void (VISE_CALL *StickFn)(void*,float,float);
typedef void (VISE_CALL *TriggerFn)(void*,uint32_t,float,float,float);
#include "aim.h"
#include "cycle_pad.h"
static void *stickNext,*triggerNext;
static vise_handle_t stickHandle,triggerHandle;
static _Atomic uint64_t request;
static bool installed;
static void publish(uint64_t now,unsigned walk,unsigned gas,unsigned brake){
    uint64_t amounts=walk|(gas<<8)|(brake<<16);
    atomic_store(&request,amounts?((now<<24)|amounts):0);
}
static unsigned level(unsigned n){
    uint64_t q=atomic_load(&request);
    unsigned amount=(q>>(n*8))&255;
    if(!amount||amount==100||((GetTickCount64()-(q>>24))&0xffffffffffULL)>150)return 0;
    return amount;
}
// One bit per path per cue, reported only on exit. No logging in pad callbacks.
enum { CUE_SPIN=1, CUE_MOVE=2, CUE_PLACE=4 };
static _Atomic unsigned cueDelivered;
static void sawCueInput(unsigned bit){
    if(!(atomic_load_explicit(&cueDelivered,memory_order_relaxed)&bit))
        atomic_fetch_or_explicit(&cueDelivered,bit,memory_order_relaxed);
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
            if(dx||dy)sawCueInput(placeKeys?CUE_PLACE:CUE_MOVE);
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
            sawCueInput(CUE_SPIN);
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
        if(key(forwardKey)||key(bypassKey)||brakeDown(ride))
            y=pedalDown(ride)?(key(bypassKey)?-1.f:-(float)(ride&255)*.01f):0.f;
        ((StickFn)stickNext)(pad,steeringAxis(x),y);return;
    }
    unsigned pct=level(0);
    if(pct&&focused()&&x>=-1&&x<=1&&y>=-1&&y<=1&&(x||y)&&!key(bypassKey)){
        int dx=key(rightKey)-key(leftMove),dy=key(backKey)-key(forwardKey);
        // Restrict scaling to components matching held keyboard directions.
        // The runtime converts stick Y to game coordinates (forward is negative).
        if((!x||dx*x>0)&&(!y||dy*y>0)){
            float r=sqrtf(x*x+y*y),limit=pct*.01f;
            if(r>limit){float m=limit/r;x*=m;y*=m;}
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
    ((StickFn)stickNext)(pad,steeringAxis(x),y);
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
            if(brakeDown(ride)){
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
    char buf[112];snprintf(buf,sizeof buf,"GK1000: VISE stick=%d triggers=%d (0 = OK)",a,b);note(buf);
    return installed=a==VISE_OK&&b==VISE_OK;
}
