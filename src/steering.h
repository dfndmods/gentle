static _Atomic int preset,releaseMs=100;
#include <stdatomic.h>
#include <math.h>
static int toggleKey=191,lessKey=188,moreKey=190;
static int limit=60,defaultLimit=60;
static int steerStep=5,wheelStep=4;
static bool steering,steerEnabled=true,steerPrev=true,steerValid;
static uint64_t steerShown,chordStart;
static int trim;
static bool middleReset=true,middleWasDown=true;
static _Atomic uint64_t stickCommand;
static unsigned tapMs=70,fullMs=100;
// Track the same press across tick and pad callbacks. Release/reversal restarts it.
static _Atomic uint64_t press,tail;
static _Atomic int lastAxis;
static uint64_t heldFor(int dir,uint64_t now){
    if(!dir){atomic_store(&press,0);return 0;}
    uint64_t old=atomic_load(&press),side=dir>0?1:2;
    for(;;){
        if((old&3)==side)return now>=(old>>2)?now-(old>>2):0;
        if(atomic_compare_exchange_weak(&press,&old,(now<<2)|side))return 0;
    }
}
static void clearSteer(void){
    atomic_store(&tail,0);atomic_store(&lastAxis,0);
    trim=0;steerShown=0;steerValid=false;
    atomic_store(&stickCommand,0);atomic_store(&press,0);
}
static void steerTick(uint64_t now){
    steerValid=true;
    bool lo=key(lessKey),hi=key(moreKey);
    int before=limit;
    if(lo&&hi){
        if(trim!=2&&trim!=3){trim=2;chordStart=now;}
        if(trim==2&&now-chordStart>=1000){limit=60;trim=3;steerShown=now;}
    }else if(lo||hi){
        if(!trim)trim=lo?-1:1;
    }else{
        if(trim==1||trim==-1)limit+=trim*steerStep;
        trim=0;
    }
    if(limit<25)limit=25;
    if(limit>100)limit=100;
    if(limit!=before){dirty=true;changed=steerShown=now;}
    if(now-(atomic_load(&stickCommand)>>8)>150)atomic_store(&press,0);
    int dir=key(rightKey)-key(leftMove);
    heldFor(dir,now);
    if(!dir){
        int old=atomic_exchange(&lastAxis,0);
        if(old)atomic_store(&tail,(now<<16)|(unsigned)(old+10000));
    }else atomic_store(&tail,0);
    atomic_store(&stickCommand,(now<<8)|(unsigned)limit);
}
// Return from the last delivered deflection, with no delay before reversal.
static float steeringAxis(float x){
    uint64_t q=atomic_load(&stickCommand),now=GetTickCount64();
    if(!q)return x;
    if(now-(q>>8)>150||!focused()){
        atomic_store(&press,0);atomic_store(&tail,0);atomic_store(&lastAxis,0);return x;
    }
    int dir=key(rightKey)-key(leftMove);
    uint64_t elapsed=heldFor(dir,now);
    if(!dir){
        int old=atomic_exchange(&lastAxis,0);
        if(old)atomic_store(&tail,(now<<16)|(unsigned)(old+10000));
        uint64_t t=atomic_load(&tail);
        unsigned duration=releaseMs;
        if(x||!t||now-(t>>16)>=duration){atomic_store(&tail,0);return x;}
        return ((int)(t&65535)-10000)*.0001f*(1.f-(float)(now-(t>>16))/duration);
    }
    atomic_store(&tail,0);
    if(dir*x<=0||fabsf(x)>1){atomic_store(&lastAxis,0);return x;}
    float cap=(q&255)*.01f;
    if(elapsed>=tapMs+fullMs)cap=1;
    else if(elapsed>tapMs){
        float t=(float)(elapsed-tapMs)/fullMs;
        switch(preset){case 1:t=t*t*(3-2*t);break;case 2:t=t*t;break;case 3:t=t*(2-t);break;}
        cap+=(1.f-cap)*t;
    }
    float out=fabsf(x)>cap?copysignf(cap,x):x;
    atomic_store(&lastAxis,(int)lroundf(out*10000));
    return out;
}
