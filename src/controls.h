#pragma once
enum { NONE, WALK, GAS, BRAKE, RESET, SPRINT };
static int sprintPct=100;
static Settings defaults;
enum { WALK_MAX=100, RUN_START=76 };
static int walkFloor=21,fastEntry=21; // physical dead zone, not a gauge position
static float walkPressure(unsigned w){
    if(w>=40)return w*.01f;
    return (walkFloor+(w-1)*((40-walkFloor)/39.f))*.01f;
}
static float sprintPressure(unsigned s){
    if(s<RUN_START)return (fastEntry+(s-1)*((80-fastEntry)/74.f))*.01f;
    return .81f+(s-RUN_START)*(.19f/24.f);
}
static int walkValue(int value){return value<1?1:value>WALK_MAX?WALK_MAX:value;}
static const char *offText;
static uint64_t offUntil;
static void showOff(const char *label,uint64_t now){
    offText=label;offUntil=now+1100;
}
static bool linked=true;
// The saved 5..100 wheel position drives both ranges independently.
static int gasLow=5,gasHigh=100,brakeLow=40,brakeHigh=100;
static int mappedPressure(int level,int lo,int hi){
    if(level<=5)return lo;
    if(level>=100)return hi;
    return lo+((level-5)*(hi-lo)+47)/95;
}
static int gasAt(int position){return mappedPressure(position,gasLow,gasHigh);}
static int brakeAt(int position){return mappedPressure(position,brakeLow,brakeHigh);}
static int driveBar(void){
    return gasHigh==gasLow&&brakeHigh!=brakeLow?settings.brake:gasAt(settings.gas);
}
static void syncBrake(Settings *s){
    if(linked&&s->gas)s->brake=brakeAt(s->gas);
}
// Keep the reset targets separate from the starting wheel positions.
// A legacy INI supplies its old pressure values for both.
static void initialPositions(int walk,int drive){
    defaults=settings;
    if(settings.walk)settings.walk=walkValue(walk);
    if(settings.gas)settings.gas=drive;
    syncBrake(&settings);
}
static int minusKey=189,plusKey=187,step=5,resetMs=1000;
static int hudEnabled=1,opacity=70,scale=100,showPressure=1,fadeMs=2000;
static int mode,feedback;
static uint64_t changed,shownAt;
static bool dirty;
// Defer a single step until release so rolling onto a chord cannot trim first.
static void controls(Input i,bool foot,bool minus,bool plus,uint64_t now){
    static bool waitRelease,chord;
    static uint64_t together;
    static int pending,delta;
    int active=foot&&i.walkMod&&settings.walk?1:
        i.vehicle&&settings.gas&&(i.driveMod||settings.inverse)?2:0;
    if(active!=mode){
        feedback=NONE;mode=active;
        pending=0;chord=false;waitRelease=minus||plus;
    }
    if(!active||waitRelease){
        waitRelease=minus||plus;return;
    }
    if(minus&&plus){
        pending=0;
        if(!chord){chord=true;together=now;}
        if(now-together<(unsigned)resetMs)return;
        if(mode==1)settings.walk=defaults.walk;
        else {settings.gas=defaults.gas;settings.brake=defaults.brake;}
        chord=false;waitRelease=true;
        feedback=RESET;note("GK1000: defaults restored");
    }else if(chord){
        chord=false;waitRelease=minus||plus;return;
    }else if(minus||plus){
        if(!pending){
            pending=mode==1?WALK:(!linked&&i.driveMod&&i.s&&!i.w)?BRAKE:GAS;
            delta=plus?step:-step;
            feedback=pending;shownAt=now;
        }
        return;
    }else{
        feedback= pending>0?pending:feedback;
        int target=pending;pending=0;
        if(target<=0)return;
        int *p=target==WALK?&settings.walk:target==GAS?&settings.gas:&settings.brake;
        *p=target==WALK?walkValue(*p+delta):adjusted(*p,delta);
        if(target==GAS)syncBrake(&settings);
    }
    shownAt=changed=now;dirty=true;
}
static const char *vehicleTitle(void);
static float caption(char *buf,size_t n,Input i,uint64_t now){
    if(!feedback||!mode||!hudEnabled||(mode==1&&i.shift!=(feedback==SPRINT)))return 0;
    uint64_t elapsed=now-shownAt;
    if(elapsed>=(unsigned)fadeMs)return 0;
    bool gas=i.driveMod!=settings.inverse;
    if(feedback==SPRINT){
        if(showPressure)snprintf(buf,n,"GENTLE SPRINT %d%%",sprintPct);
        else snprintf(buf,n,"GENTLE SPRINT");
    }else if(feedback==RESET)snprintf(buf,n,"DEFAULTS RESTORED");
    else if(showPressure&&!(linked&&feedback==GAS))
        snprintf(buf,n,"%s %d%%",feedback==WALK?("GENTLE WALK"):feedback==GAS?"THROTTLE":"BRAKE",
            feedback==WALK?settings.walk:feedback==GAS?gasAt(settings.gas):settings.brake);
    else if(!showPressure)snprintf(buf,n,"%s",mode==1?("GENTLE WALK"):vehicleTitle());
    else if(mode==1)snprintf(buf,n,"%s %d%%","GENTLE WALK",settings.walk);
    else if(gas&&i.driveMod)snprintf(buf,n,"GAS %d%%   BRAKE %d%%",gasAt(settings.gas),settings.brake);
    else if(gas)snprintf(buf,n,"GAS %d%%",gasAt(settings.gas));
    else snprintf(buf,n,"BRAKE %d%%",settings.brake);
    float fade=(fadeMs-elapsed)/350.f;
    return opacity*.01f*(fade<1.f?fade:1.f);
}
