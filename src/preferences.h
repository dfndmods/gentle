// Persistent overrides are separate from the user's base configuration.
enum { TAB_COUNT=11 };
static int page,previewMode=2,minScale=100,normalScale=100;
static bool menuHeld(void){return menuKey==MENU_CHORD?(key('M')&&key(17)&&key(16)):key(menuKey);}

static bool opened;
enum { UI_MENU, WALK_BIND, DRIVE_BIND, RT_BIND, LT_BIND, BYPASS, RESET_BIND, MINUS_BIND, PLUS_BIND, STEER_BIND, LESS, MORE, GO_FORWARD, GO_BACK, GO_LEFT, GO_RIGHT, POOL_BIND, SPIN_BIND, CYCLE_JUMP, CYCLE_BRAKE, POWER_BIND,SIG_LEFT,SIG_RIGHT,BINDS };
static const int stockKeys[BINDS]={MENU_CHORD,'Z','Z','Z','X',16,4,189,187,191,188,190,'W','S','A','D','P','F',32,17,POWER_CHORD,0,0};
static int bindValue(int n){
    switch(n){
    case UI_MENU:return menuKey;
    case WALK_BIND:return walkKey;
    case DRIVE_BIND:return driveKey;
    case RT_BIND:return rtKey;
    case LT_BIND:return leftKey;
    case BYPASS:return bypassKey;
    case RESET_BIND:return resetKey;
    case MINUS_BIND:return minusKey;
    case PLUS_BIND:return plusKey;
    case STEER_BIND:return toggleKey;
    case LESS:return lessKey;
    case MORE:return moreKey;
    case GO_FORWARD:return forwardKey;
    case GO_BACK:return backKey;
    case GO_LEFT:return leftMove;
    case GO_RIGHT:return rightKey;
    case POOL_BIND:return poolKey;
    case SPIN_BIND:return spinKey;
    case CYCLE_JUMP:return cycleJumpKey;
    case CYCLE_BRAKE:return cycleBrakeKey;
    case POWER_BIND:return powerKey;
    case SIG_LEFT:return sigLeft;
    case SIG_RIGHT:return sigRight;
    default:return 0;
    }
}
static void syncSignals(void){
    if(sigEnabled)sigEnabled=sigLeft&&sigRight&&!(sigLeft=='Q'&&sigRight=='E')?1:2;
}
static void assign(int n,int code){
    switch(n){
#define B(N,V) case N: V=code;break
    B(UI_MENU,menuKey);B(WALK_BIND,walkKey);B(DRIVE_BIND,driveKey);B(RT_BIND,rtKey);
    B(LT_BIND,leftKey);B(BYPASS,bypassKey);B(RESET_BIND,resetKey);B(MINUS_BIND,minusKey);
    B(PLUS_BIND,plusKey);B(STEER_BIND,toggleKey);B(LESS,lessKey);B(MORE,moreKey);
    B(GO_FORWARD,forwardKey);B(GO_BACK,backKey);B(GO_LEFT,leftMove);B(GO_RIGHT,rightKey);B(POOL_BIND,poolKey);B(SPIN_BIND,spinKey);B(CYCLE_JUMP,cycleJumpKey);B(CYCLE_BRAKE,cycleBrakeKey);
    B(POWER_BIND,powerKey);B(SIG_LEFT,sigLeft);B(SIG_RIGHT,sigRight);
#undef B
    }
    if(n==SIG_LEFT||n==SIG_RIGHT)syncSignals();
}
static int upgradePower(int code,bool migrated){
    return !migrated&&code==119?POWER_CHORD:code;
}
static bool shared(int n){return n>=WALK_BIND&&n<=RT_BIND;}
static bool bindOK(int n,int code){
    if(n==UI_MENU&&code==MENU_CHORD)return true;
    if(n==POWER_BIND&&code==POWER_CHORD)return true;
    if(!code&&(n==SIG_LEFT||n==SIG_RIGHT))return true;
    if(code<1||code>254||code==27||code==9||code==13||code==8||code==1||code==2)return false;
    for(int j=0;j<BINDS;j++)if(j!=n&&bindValue(j)==code&&!(shared(j)&&shared(n)))return false;
    return true;
}
enum {UI_SIZE,ALPHA,XPOS,BASE,FADE,PREVIEW,WALKDEF,GASDEF,WHEEL,STEP,LINK,ASSIST,MIDDLE,STEERDEF,CURVE,TAP,RISE,FALL,INCR,G_AUTO,G_LEVEL,G_STEP,G_SMOOTH,G_WHEEL,G_MANUAL,G_VISUAL,RETIRED1,P_AUTO,P_AIM,P_FLOOR,P_SPIN,P_PLACE,P_KEYS,P_INV,P_VISUAL,C_ENABLE,C_SPEED,C_STEP,C_RIDE,C_SPRINT,C_JUMP,C_BRAKE_MODE,SWIM_MODE,IDLE_MODE,IDLE_STAND,IDLE_WALL,IDLE_CAR,IDLE_LEDGE,IDLE_RAIL,IDLE_ORDER,IDLE_PROPS,GLOBAL_Z,DEFAULT_ON,RETIRED2,GAS_LO,GAS_HI,STOP_LO,STOP_HI,NAV_WHEEL,SIGNALS,BOOT,PRESS_STEP,HUD_STYLE,MIN_SIZE,WALK_ON,DRIVE_ON,STEER_ON,GYM_ON,SPORT_ON,PRESS_ON,PRESS_HOLD,K_ENABLE,K_GEAR,K_SHIFT,K_BRAKE,K_SOURCE,K_ANALOG,K_SLOW,K_INTERVAL,SPRINT_PACE,OPTCOUNT};
typedef struct {const char *title;int low,high,step,initial;} Setting;
static const Setting fields[OPTCOUNT]={
 {"HUD size",50,175,1,100},{"Transparency",0,90,1,30},{"Left edge",0,240,1,31},{"Bottom edge",450,1050,1,755},{"Display time",500,5000,100,2000},{"Preview",1,3,1,2},
 {"Walk reset pace",1,WALK_MAX,1,40},{"Drive reset position",5,100,1,50},{"Wheel step",0,20,1,4},{"Key step",1,20,1,5},{"Linked braking",0,1,1,1},{"Engine start assist",0,1,1,1},{"Reset shortcut",0,1,1,1},
 {"Starting strength",25,100,1,60},{"Ramp curve",0,3,1,0},{"Tap window",0,250,5,70},{"Ramp up",10,500,5,100},{"Return to centre",0,500,5,100},{"Key step",1,25,1,5},
 {"Auto detect",0,1,1,1},{"Release speed",10,100,1,GYM_DEFAULT},{"Wheel step",1,20,1,5},{"Smooth curve",0,1,1,1},{"Pressure wheel only",0,1,1,1},{"Manual set",0,1,1,0},{0},
 {"",21,100,1,40},{0},{"Aim sensitivity",1,100,1,100},{"Aim deadzone offset",0,40,1,15},{"Spin sensitivity",5,100,5,50},{"Ball positioning",10,100,5,100},{"Mouse aim",0,1,1,1},{"Invert vertical aim",0,1,1,0},{0},
 {"Gentle Cycle",0,1,1,1},{"Cycle speed",48,100,1,60},{"Wheel step",1,20,1,4},{"This ride",0,3,1,0},{"Sprint button",0,2,1,0},{"Jump button",0,3,1,1},{"Brake trigger",0,2,1,1},{"Swim sprint",0,3,1,1},{"Activation",0,2,1,1},
 {"Standing",0,2,1,2},{"Wall leans",0,2,1,2},{"Car leans",0,2,1,2},{"Ledge sitting",0,2,1,2},{"Railings",0,1,1,1},{"Pose order",0,1,1,1},{"Prop poses",0,1,1,1},
 {"Shared toggle",0,1,1,1},{"Assists at launch",0,2,1,1},{"",0,2,1,1},
 {"Acceleration",5,100,1,5},{"Accel end",5,100,1,100},{"Braking",5,100,1,40},{"Brake end",5,100,1,100},{"Menu scrolling",0,2,1,1},{"Q / E indicators",0,1,1,1},{"Plugin on at launch",0,1,1,1},{"Pressure wheel step",1,25,1,5},
 {"Gentle HUD",0,2,1,0},{"HUD size",50,175,1,100},{"Gentle Walk",0,1,1,1},{"Gentle Drive",0,1,1,1},
 {"Gentle Steering",0,1,1,1},{"Gentle Gym",0,1,1,1},{"Pool & Golf",0,1,1,1},{"Gentle Pressure",0,1,1,1},{"Hold threshold",100,1500,25,250},
 {"Gentle Kayak",0,1,1,1},
 {"Paddle speed",0,3,1,1},
 {"Shift / Ctrl",0,1,1,0},
 {"Space action",0,1,1,1},
 {"Forward input",0,1,1,0},
 {"Slow mode",0,1,1,0},
 {"Slow effort",20,90,5,55},
 {"Fastest interval",100,500,20,120},{"Sprint pace",1,100,1,100}};
static bool retired(int n){return (n>=K_BRAKE&&n<=K_SLOW)||n==RETIRED1||n==RETIRED2||n==G_VISUAL||n==P_VISUAL||n==P_AUTO;}
static int value(int n){
    switch(n){
    case UI_SIZE:return normalScale;
    case ALPHA:return 100-opacity;
    case XPOS:return hudLeft;
    case BASE:return hudBottom;
    case FADE:return fadeMs;
    case PREVIEW:return previewMode;
    case SPRINT_PACE:return sprintPct;
    case WALKDEF:return defaults.walk;
    case GASDEF:return defaults.gas;
    case WHEEL:return wheelStep;
    case STEP:return step;
    case LINK:return linked;
    case ASSIST:return assist;
    case MIDDLE:return middleReset;
    case STEERDEF:return limit;
    case CURVE:return preset;
    case TAP:return tapMs;
    case RISE:return fullMs;
    case FALL:return releaseMs;
    case INCR:return steerStep;
    case G_AUTO:return gymAuto;
    case G_LEVEL:return gymLevel;
    case G_STEP:return gymStep;
    case G_SMOOTH:return gymSmooth;
    case G_WHEEL:return wheelOnly;
    case G_MANUAL:return gymManual;
    case G_VISUAL:return 0;
    case RETIRED1:return 0;
    case P_AUTO:return 0;
    case P_AIM:return poolAim;
    case P_FLOOR:return aimFloor;
    case P_SPIN:return poolSpin;
    case P_PLACE:return poolPlace;
    case P_KEYS:return poolKeys;
    case P_INV:return poolInvert;
    case P_VISUAL:return 0;
    case C_ENABLE:return cycleEnabled;
    case C_SPEED:return cycleSpeed;
    case C_STEP:return cycleStep;
    case C_RIDE:return rideOverride;
    case C_SPRINT:return cycleSprint;
    case C_JUMP:return jumpButton;
    case C_BRAKE_MODE:return bikeBrakeMode;
    case SWIM_MODE:return swimMode;
    case IDLE_MODE:return idleMode;
    case IDLE_STAND:return standingMode;
    case IDLE_WALL:return wallMode;
    case IDLE_CAR:return vehicleMode;
    case IDLE_LEDGE:return ledgeMode;
    case IDLE_RAIL:return railMode;
    case IDLE_ORDER:return shuffleIdle;
    case IDLE_PROPS:return idleProps;
    case GLOBAL_Z:return sharedZ;
    case DEFAULT_ON:return startOn;
    case RETIRED2:return 0;
    case GAS_LO:return gasLow;
    case GAS_HI:return gasHigh;
    case STOP_LO:return brakeLow;
    case STOP_HI:return brakeHigh;
    case NAV_WHEEL:return navMode;
    case SIGNALS:return sigEnabled!=0;
    case BOOT:return bootEnabled;
    case PRESS_STEP:return pressureStep;
    case HUD_STYLE:return hudMode;
    case MIN_SIZE:return minScale;
    case WALK_ON:return walkAllowed;
    case DRIVE_ON:return driveAllowed;
    case STEER_ON:return steerAllowed;
    case GYM_ON:return gymAllowed;
    case SPORT_ON:return sportsAllowed;
    case PRESS_ON:return pressureAllowed;
    case K_ENABLE:return kayakEnabled;
    case K_GEAR:return kayakGear;
    case K_SHIFT:return kayakShift;
    case K_BRAKE:return 0;
    case K_SOURCE:return 0;
    case K_ANALOG:return 0;
    case K_SLOW:return 0;
    case K_INTERVAL:return kayakInterval;
    case PRESS_HOLD:return holdMs;
    default:return 0;
    }
}
static void setValue(int n,int v,bool live){
    const Setting *f=&fields[n];
    if(v<f->low)v=f->low;
    if(v>f->high)v=f->high;
    switch(n){
    case SIGNALS:sigEnabled=v;syncSignals();break;case BOOT:bootEnabled=v;break;
    case NAV_WHEEL:navMode=v;break;
    case IDLE_PROPS:idleProps=v;break;
    case GLOBAL_Z:
        if(live&&sharedZ!=v){
            modesChanged(GetTickCount64());
            masterPending=false;walkWanted=driveWanted=masterOn;
            if(!v)masterOn=true;
        }
        sharedZ=v;break;
    case DEFAULT_ON:
        if(live&&v!=startOn)modesChanged(GetTickCount64());
        startOn=v;break;
    case GAS_LO:gasLow=v>gasHigh?gasHigh:v;break;
    case GAS_HI:gasHigh=v<gasLow?gasLow:v;break;
    case STOP_LO:brakeLow=v>brakeHigh?brakeHigh:v;break;
    case STOP_HI:brakeHigh=v<brakeLow?brakeLow:v;break;
    case IDLE_STAND:standingMode=v;break;case IDLE_WALL:wallMode=v;break;
    case IDLE_CAR:vehicleMode=v;break;case IDLE_LEDGE:ledgeMode=v;break;
    case IDLE_RAIL:railMode=v;break;case IDLE_ORDER:shuffleIdle=v;break;
    case IDLE_MODE:idleMode=v;break;case SWIM_MODE:swimMode=v;break;case C_JUMP:jumpButton=v;break;case C_BRAKE_MODE:bikeBrakeMode=v;break;
    case C_ENABLE:cycleEnabled=v;break;case C_SPEED:cycleSpeed=v;break;
    case C_STEP:cycleStep=v;break;case C_RIDE:rideOverride=v;break;case C_SPRINT:cycleSprint=v;break;
    case P_AIM:poolAim=v;break;case P_FLOOR:aimFloor=v;break;
    case P_SPIN:poolSpin=v;break;case P_PLACE:poolPlace=v;break;case P_KEYS:poolKeys=v;break;case P_INV:poolInvert=v;break;
    case G_AUTO:gymAuto=v;break;case G_LEVEL:gymLevel=v;break;case G_STEP:gymStep=v;break;
    case PRESS_STEP:pressureStep=v;break;case G_SMOOTH:gymSmooth=v;break;case G_WHEEL:wheelOnly=v;break;
    case G_MANUAL:gymManual=gymAllowed&&v;manualUntil=GetTickCount64()+12000;break;
    case HUD_STYLE:hudMode=v;hudEnabled=v!=2;scale=v==1?minScale:normalScale;break;
    case MIN_SIZE:minScale=v;if(hudMode==1)scale=v;break;
    case WALK_ON:walkAllowed=v;break;case DRIVE_ON:driveAllowed=v;break;
    case STEER_ON:steerAllowed=v;break;case GYM_ON:gymAllowed=v;if(!v)gymManual=false;break;
    case SPORT_ON:sportsAllowed=v;break;case PRESS_ON:pressureAllowed=v;break;
    case K_ENABLE:kayakEnabled=v;break;
    case K_GEAR:kayakGear=v;break;
    case K_SHIFT:kayakShift=v;break;
    case K_BRAKE:break;
    case K_SOURCE:break;
    case K_ANALOG:break;
    case K_SLOW:break;
    case K_INTERVAL:kayakInterval=v;break;
    case PRESS_HOLD:holdMs=v;break;
    case UI_SIZE:normalScale=v;if(hudMode!=1)scale=v;break;case ALPHA:opacity=100-v;break;case XPOS:hudLeft=v;break;
    case BASE:hudBottom=v;break;case FADE:fadeMs=v;break;case PREVIEW:previewMode=v;break;
    case SPRINT_PACE:sprintPct=v;break;
    case WALKDEF:defaults.walk=walkValue(v);break;
    case GASDEF:defaults.gas=v;break;
    case WHEEL:wheelStep=v;break;case STEP:step=v;break;case LINK:linked=true;break;
    case ASSIST:assist=v;break;case MIDDLE:middleReset=v;break;
    case STEERDEF:if(live)limit=v;break;case CURVE:preset=v;break;
    case TAP:tapMs=v;break;case RISE:fullMs=v;break;case FALL:releaseMs=v;break;case INCR:steerStep=v;break;
    }
    if(n>=GAS_LO&&n<=STOP_HI)linked=true;
    if((n>=GAS_LO&&n<=STOP_HI)||n==GASDEF||n==LINK){syncBrake(&defaults);syncBrake(&settings);}
    if(live&&(n==STEERDEF||n==LINK||n==SPRINT_PACE)){dirty=true;changed=GetTickCount64();}
}
#include <wchar.h>
// Use fresh keys so the previous millisecond values are never read as percentages.
static void optionKey(wchar_t *k,int n){

    if(n>=PRESS_STEP){
        static const wchar_t *const extra[]={L"PressureWheelStep",L"HudStyle",L"MinimalScale",L"WalkOn",L"DriveOn",L"SteerOn",L"GymOn",L"SportsOn",L"PressureOn",L"HoldThreshold",L"kayakEnabled",L"kayakGear",L"kayakShift",L"kayakBrake",L"kayakSource",L"kayakAnalog",L"kayakSlow",L"kayakIntervalV2",L"SprintPace"};
        _Static_assert(sizeof extra/sizeof *extra==OPTCOUNT-PRESS_STEP,"missing preference");
        wcscpy(k,extra[n-PRESS_STEP]);return;
    }
    if(n>IDLE_MODE){
        static const wchar_t *names[]={L"IdleStanding",L"IdleWall",L"IdleCar",L"IdleLedge",L"IdleRail",L"IdleShuffle",L"IdleProps",L"SharedToggle",L"StartOn",L"Reserved",L"GasMin",L"GasMax",L"BrakeMin",L"BrakeMax",L"MenuScrolling",L"IndicatorsOn",L"PluginStart"};
        _Static_assert(sizeof names/sizeof *names==PRESS_STEP-IDLE_MODE-1,"missing legacy preference");
        wcscpy(k,names[n-IDLE_MODE-1]);return;
    }
    if(n==G_WHEEL){wcscpy(k,L"PressureWheelOnly63");return;}

    if(n==IDLE_MODE){wcscpy(k,L"GentleIdle");return;}
    if(n==SWIM_MODE){wcscpy(k,L"UnderwaterSprint");return;}
    if(n==C_BRAKE_MODE){wcscpy(k,L"BikeBrakeTrigger35");return;}
    if(n==C_JUMP){wcscpy(k,L"CycleHop33");return;}
    if(n==P_AIM){wcscpy(k,L"SportsAimGain24");return;}
    if(n==P_FLOOR)wcscpy(k,L"AimFloor");
    else if(n==P_PLACE)wcscpy(k,L"PoolPlacementSpeed");
    else if(n==P_KEYS)wcscpy(k,L"SportsMouseAim");
    else if(n==G_LEVEL)wcscpy(k,L"GymSpeed");
    else if(n==G_STEP)wcscpy(k,L"GymSpeedStep");
    else swprintf(k,24,L"Option%d",n);
}
#ifndef TEST
static wchar_t prefs[4096];
static int persisted[OPTCOUNT+BINDS];
static bool hasPowerFormat;
static int savedPage;
static void loadPanel(void){
    wcscpy(prefs,ini);wcscpy(wcsrchr(prefs,L'\\')+1,L"Gentle.settings.ini");
    wchar_t k[24];
    normalScale=minScale=scale;hudMode=hudEnabled?0:2;
    page=GetPrivateProfileIntW(L"DisplayAndInput",L"LastTab",0,prefs);
    if(page<0||page>=TAB_COUNT)page=0;
    savedPage=page;
    axisAssist=(int)fmin(71,GetPrivateProfileIntW(L"DisplayAndInput",L"PoolAxisAssist",71,prefs));
    if(!GetPrivateProfileIntW(L"DisplayAndInput",L"Option10",linked,prefs)&&
       GetPrivateProfileIntW(L"DisplayAndInput",L"BrakeMin",-1,prefs)==-1&&settings.brake>=5)
        brakeLow=brakeHigh=settings.brake;
    int legacySignals=GetPrivateProfileIntW(L"DisplayAndInput",L"IndicatorMode49",-1,prefs);
    int savedSignals=GetPrivateProfileIntW(L"DisplayAndInput",L"IndicatorsOn",-1,prefs);
    if(savedSignals<0&&legacySignals==0)sigEnabled=0;
    for(int n=0;n<OPTCOUNT;n++){
        if(retired(n))continue;
        optionKey(k,n);
        int x=GetPrivateProfileIntW(L"DisplayAndInput",k,-1,prefs);
        if(n==C_JUMP&&x<0){int old=GetPrivateProfileIntW(L"DisplayAndInput",L"Option40",0,prefs);x=old>0&&old<=3?old:1;}
        if(n!=SPRINT_PACE&&n!=STEERDEF&&n!=G_MANUAL&&n!=C_RIDE&&x>=0)setValue(n,x,false);
    }
    for(int n=0;n<BINDS;n++){
        swprintf(k,24,L"Key%d",n);
        int x=GetPrivateProfileIntW(L"Controls",k,-1,prefs);
        if(n==UI_MENU&&x==MENU_CHORD)menuKey=x;
        else if(n>=POWER_BIND){
            if(n==POWER_BIND)x=upgradePower(x,GetPrivateProfileIntW(L"Controls",L"PowerFormat",0,prefs)>0);
            if(x>0&&bindOK(n,x))assign(n,x);
            if(n==POWER_BIND&&!bindOK(n,powerKey)){
                powerKey=POWER_CHORD;
            }
        }else if(x>0&&x<255)assign(n,x);
        // An earlier build stored the only brake binding in slot 18.
        else if(n==CYCLE_BRAKE&&cycleJumpKey!=32){
            int previous=cycleJumpKey;
            int jump=32;
            for(int j=0;j<CYCLE_JUMP;j++)if(bindValue(j)==32)jump=17;
            if(jump!=previous){
                assign(CYCLE_BRAKE,previous);
                assign(CYCLE_JUMP,jump);
            }
        }
    }
    if(savedSignals<0&&legacySignals==1&&(!sigLeft||!sigRight))sigEnabled=0;
    syncSignals();
    hasPowerFormat=GetPrivateProfileIntW(L"Controls",L"PowerFormat",0,prefs)>0;
    for(int n=0;n<OPTCOUNT+BINDS;n++)persisted[n]=n<OPTCOUNT?value(n):bindValue(n-OPTCOUNT);
}
static void saveExtras(void){
    int ids[]={P_AIM,C_SPEED,K_GEAR};
    for(unsigned j=0;j<sizeof ids/sizeof *ids;j++){
        if(persisted[ids[j]]==value(ids[j]))continue;
        wchar_t k[24],v[24];optionKey(k,ids[j]);swprintf(v,24,L"%d",value(ids[j]));
        if(!WritePrivateProfileStringW(L"DisplayAndInput",k,v,prefs))note("GK1000: movement/aim setting write failed");
        else persisted[ids[j]]=value(ids[j]);
    }
}
static void saveGym(void){
    wchar_t k[24],buf[24];
    if(persisted[G_LEVEL]==gymLevel)return;
    optionKey(k,G_LEVEL);swprintf(buf,24,L"%d",gymLevel);
    if(!WritePrivateProfileStringW(L"DisplayAndInput",k,buf,prefs))note("GK1000: pressure write failed");
    else persisted[G_LEVEL]=gymLevel;
}
static void savePanel(void){
    int selected=terrain;selectTune(LAND);saveTunes();
    wchar_t k[24],buf[24];bool ok=true;
    for(int n=0;n<OPTCOUNT+BINDS;n++){
        if(retired(n)||n==SPRINT_PACE||n==G_MANUAL||n==C_RIDE)continue;
        bool b=n>=OPTCOUNT;int j=b?n-OPTCOUNT:n;
        int current=b?bindValue(j):value(j);
        if(current==persisted[n])continue;
        if(b)swprintf(k,24,L"Key%d",j);else optionKey(k,j);
        swprintf(buf,24,L"%d",current);
        if(!WritePrivateProfileStringW(b?L"Controls":L"DisplayAndInput",k,buf,prefs))ok=false;
        else persisted[n]=current;
    }
    if(savedPage!=page){
        swprintf(buf,24,L"%d",page);
        if(WritePrivateProfileStringW(L"DisplayAndInput",L"LastTab",buf,prefs))savedPage=page;
        else ok=false;
    }
    if(ok&&!hasPowerFormat&&powerKey!=POWER_CHORD){
        ok=WritePrivateProfileStringW(L"Controls",L"PowerFormat",L"1",prefs)!=0;
        hasPowerFormat=ok;
    }
    if(!ok)note("GK1000: settings write failed");
    saveChanges();selectTune(selected);
}
#else
static void saveExtras(void){}
static int savedGymLevel;
static void saveGym(void){savedGymLevel=gymLevel;}
static void savePanel(void){saveChanges();}
#endif
