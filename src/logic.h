#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct {int walk,gas,brake; bool inverse;} Settings;
typedef struct {bool vehicle,walkMod,driveMod,w,a,s,d,shift;} Input;

typedef struct {bool running; unsigned long long start;} Ramp;
static bool gasMode(Settings c,Input i){
    return i.vehicle && c.gas && (i.driveMod!=c.inverse) && !i.s;
}
static int adjusted(int current,int change){
    int p=current+change;
    return p<5?5:p>100?100:p;
}
static int rampPercent(Ramp *r,Settings c,Input i,unsigned long long now,int start,int duration){
    if(!gasMode(c,i)||!i.w){r->running=false;return 0;}
    if(!r->running){r->start=now;r->running=true;}
    unsigned long long ms=now-r->start;
    if(duration<=0||ms>=(unsigned)duration||start>=c.gas)return c.gas;
    return start+(c.gas-start)*(int)ms/duration;
}
