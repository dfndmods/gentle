#include "mouse.h"

typedef struct {
    bool waiting,live,latch;
    uint64_t since,fade;
    int travel;
    unsigned pct;
} TriggerPressure;
static TriggerPressure pressures[2]; // RT, LT
static bool pending,meter,locked,modalPressure,zWasDown=true,xWasDown=true;
static bool mouseOn,consumed,pressureTicked;
static int previousTrim,wheelDelta;
static unsigned percent;
static void cancelGesture(void){
    memset(pressures,0,sizeof pressures);
    pending=meter=locked=modalPressure=leftMeter=false;
    previousTrim=percent=0;
    motionEnabled=false;
}
static void endPressure(TriggerPressure *p,uint64_t now){
    p->live=p->latch=p->waiting=false;
    p->fade=now+800;
}
static void setPressure(TriggerPressure *p,int v){
    p->pct=v<0?0:v>100?100:v;
    p->travel=(p->pct*fullTravel+50)/100;
}
static bool pressureInput(bool modal,bool z,bool x,bool zr,bool xr,bool swap,uint64_t now){
    pressureTicked=true;
    if(modal!=modalPressure){cancelGesture();modalPressure=modal;}
    bool down[2]={z,x},rise[2]={zr,xr},tap=false;
    int was=leftMeter;
    // Evaluate RT last so it wins simultaneous presses.
    for(int j=1;j>=0;j--){
        TriggerPressure *p=&pressures[j],*other=&pressures[1-j];
        if(rise[j]){p->waiting=true;p->since=now;}
        if(!down[j]){
            bool shortTap=p->waiting&&now-p->since<(unsigned)holdMs;
            p->waiting=false;
            if(p->live&&!p->latch)endPressure(p,now);
            if(shortTap&&modal){
                if(p->latch)endPressure(p,now);
                else if(!other->live||other->latch){
                    if(other->latch)endPressure(other,now);
                    *p=(TriggerPressure){.live=true,.latch=true};leftMeter=j;
                }
            }else if(shortTap&&!j&&!other->live&&!other->waiting)tap=true;
        }else if(p->waiting&&(now-p->since>=(unsigned)holdMs||(other->live&&wheelNotches))){
            if(!p->live)*p=(TriggerPressure){.live=true};
            p->waiting=p->latch=false;leftMeter=j;
        }
    }
    pending=pressures[0].waiting||pressures[1].waiting;
    locked=pressures[0].latch||pressures[1].latch;
    bool both=pressures[0].live&&pressures[1].live;
    if(both&&swap)leftMeter=!leftMeter;
    if(!pressures[leftMeter].live)leftMeter=pressures[1].live;
    bool started=!meter||was!=leftMeter;
    meter=pressures[0].live||pressures[1].live;
    motionEnabled=meter&&!wheelOnly&&!pressures[leftMeter].latch;
    if(!meter){percent=previousTrim=0;return tap;}
    consumed=true;
    TriggerPressure *target=&pressures[leftMeter];
    if(motionEnabled){
        int64_t dy=mouseY();
        if(!started&&dy){
            int64_t next=target->travel-dy;
            target->travel=next<0?0:next>fullTravel?fullTravel:(int)next;
            target->pct=(target->travel*100+fullTravel/2)/fullTravel;
        }
    }
    if(wheelNotches)setPressure(target,(int)target->pct+wheelNotches*pressureStep);
    int t=key(plusKey)-key(minusKey);
    if(t&&t!=previousTrim){
        TriggerPressure *trim=&pressures[both?!leftMeter:leftMeter];
        setPressure(trim,(int)trim->pct+t*step);
    }
    previousTrim=t;percent=target->pct;
    return false;
}
static void drawPressures(uint64_t now){
    int base=hudBottom;
    bool both=pressures[0].live&&pressures[1].live;
    for(int j=0;j<2;j++){
        TriggerPressure *p=&pressures[j];
        if(!p->live&&now>=p->fade)continue;
        float a=p->live?1.f:fminf(.75f,(p->fade-now)/450.f);
        meterHUD(p->pct,j,!p->live?"RELEASED":both?(j==leftMeter?"WHEEL":"KEYS"):"",a,now);
        hudBottom-=hudPitch(4);
    }
    hudBottom=base;
}
