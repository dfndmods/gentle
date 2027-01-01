#include "vise.h"
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#ifndef TEST
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
static const vise_host_api_v1 *h;
static vise_handle_t sub;
#include "logic.h"
static _Atomic bool disabled;
static bool powerWasDown;
enum { POWER_CHORD=256+'G', MENU_CHORD=256+'M' };
static int powerKey=POWER_CHORD,bootEnabled=1,sigLeft,sigRight;
static int sigEnabled=2,sigMs=220,sigReverse=0;
static int tauntKey=0;
static _Atomic uint64_t sigGate;
static _Atomic bool sigPassE;

static bool key(int k);
static bool tauntHeld(void){return tauntKey?key(tauntKey):(key(226)||key(220));}
static bool active,failed,prevWalk=true,prevDrive=true;
static int walkKey='Z',driveKey='Z',startPct=50,rampMs;
static bool walkToggle=true,toggleMode=true;
static int holdMs=250,fullTravel=450;
static bool enabledMeter=true,leftMeter;
static int leftKey='X',rtKey='Z',resetKey=4,menuKey=MENU_CHORD;
static _Atomic int bypassKey=16,forwardKey='W',backKey='S',leftMove='A',rightKey='D';
static int kayakNative=1;
static int kayakEnabled=1,kayakGear=1,kayakTrim=47,kayakSlowPressure=65,kayakInterval=120;
static int kayakShift;
static const char *const gearNames[]={"Slow","Normal","Fast","Fastest"};
static int cycleSpeed=60,cycleStep=4,cycleEnabled=1,rideOverride,cycleSprint;
static _Atomic int cycleBrakeKey=17,cycleJumpKey=32;
static int idleProps=1,sharedZ=1,startOn=1;
static bool masterOn=true,masterPending;
static int pressureStep=5;
static uint64_t masterAt;
static int idleMode=1,standingMode=2,wallMode=2,vehicleMode=2,ledgeMode=2,railMode=1,shuffleIdle=1;
static int jumpButton=1,bikeBrakeMode=1;
static bool bypassed;
static _Atomic bool airborne;
static int poolKey='P',poolAim=100,aimFloor=15,poolSpin=50,poolPlace=100,poolKeys=1;
static _Atomic int spinKey='F';
static bool sportsAllowed=true,gymAllowed=true,walkAllowed=true,driveAllowed=true,steerAllowed=true,pressureAllowed=true;
static int hudMode;

static bool golfLive,poolInvert,poolLive,poolTicked;
static _Atomic uint64_t poolStick;
static int axisAssist=71;
static bool placing,autoPlace;
static _Atomic int64_t poolDX,poolDY;
static _Atomic bool poolCapture,windowLost;
static uint64_t extraSave;
static _Atomic bool flightPitch;

static int gaugeCeiling;
static int hudLeft=31,hudBottom=755;
enum { GYM_DEFAULT=50 };
static int gymLevel=GYM_DEFAULT,gymStep=5;
static bool gymAuto=true,gymSmooth=true,gymManual,wheelOnly=true;
static uint64_t manualUntil;
static _Atomic bool blockPanelTriggers;
static _Atomic uint64_t panelLookUntil;
static void gymCaption(char *out,size_t n){
    snprintf(out,n,"GENTLE GYM    %d%%",gymLevel);
}
static Settings settings;
static Ramp ramp;
static uint64_t carId,engineId;
static bool assist=true;
static uint64_t ped,vehicle,pauseId;
static unsigned context;
// Keep session preferences separate from the current movement context.
static bool steeringWanted,walkWanted,driveWanted;
static vise_str_view_t view(const char *s){return (vise_str_view_t){s,strlen(s)};}
static void note(const char *s){(void)s;}
static void stop(const char *s){active=false;failed=true;note(s);}
#include "controls.h"
enum { RESUME_ASSISTS=2, MODE_WALK=1, MODE_DRIVE=2, MODE_STEER=4 };
static bool modesDirty;
static void modesChanged(uint64_t now){
    modesDirty=true;changed=now;
}
// Store requested toggles only. Suspensions, live activities and trigger
// positions must never become the next launch state.
static int modeBits(void){
    return (steeringWanted?MODE_STEER:0) |
        ((sharedZ?masterOn:walkWanted)?MODE_WALK:0) |
        ((sharedZ?masterOn:driveWanted)?MODE_DRIVE:0);
}
static void restoreModes(int bits){
    if(bits<0||bits>7)bits=MODE_WALK|MODE_DRIVE;
    steeringWanted=(bits&MODE_STEER)!=0;
    bool resume=startOn==RESUME_ASSISTS;
    walkWanted=resume?(bits&MODE_WALK)!=0:startOn!=0;
    driveWanted=resume?(bits&MODE_DRIVE)!=0:startOn!=0;
    if(sharedZ)driveWanted=walkWanted;
    masterOn=!sharedZ||walkWanted;
}
static int hudPitch(int kind){return scale*(hudMode==1?44:kind==2?96:68)/100;}
static bool key(int k);
// The runner may poll triggers between script ticks. Also sample each
// physical Shift key when the binding is generic VK_SHIFT.
static bool driveBypassHeld(void){
    int k=bypassKey;
    return key(k)||(k==16&&(key(160)||key(161)));
}
static bool focused(void);
#include "steering.h"
#include "shop.h"
#ifdef TEST
#include "vehicles.h"
#endif
#ifndef TEST
static wchar_t ini[4096];
#include "config.h"
static void loadPanel(void);
static int modifier(const wchar_t *section){
    wchar_t buf[8]={0};
    GetPrivateProfileStringW(section,L"Modifier",L"Z",buf,8,ini);
    int k=buf[0]; if(k>='a'&&k<='z') k-=32;
    if(!k || buf[1] || !((k>='A'&&k<='Z')||(k>='0'&&k<='9')) || strchr("WASD",k))return 0;
    return k;
}
static int pct(const wchar_t *section,const wchar_t *key,int fallback) {
    int p=GetPrivateProfileIntW(section,key,fallback,ini);
    return p>=1&&p<=100?p:fallback;
}
// One-time copy of each missing file. Retain the old install for rollback.
static void migrateGentle(const wchar_t *dir,const wchar_t *suffix){
    wchar_t old[4096],dest[4096];
    swprintf(old,4096,L"%lsGentleKeys%ls",dir,suffix);
    swprintf(dest,4096,L"%lsGentle%ls",dir,suffix);
    if(GetFileAttributesW(dest)==INVALID_FILE_ATTRIBUTES&&GetFileAttributesW(old)!=INVALID_FILE_ATTRIBUTES)
        if(!CopyFileW(old,dest,TRUE))note("GK1000: could not migrate a previous settings file");
}
static bool configure(void){
    HMODULE mod=NULL;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCWSTR)&ini,&mod))return false;
    DWORD n=GetModuleFileNameW(mod,ini,4096);
    if(!n||n>=4050)return false;
    wchar_t *sep=wcsrchr(ini,L'\\'); if(!sep)return false;
    sep[1]=0;
    migrateGentle(ini,L".ini");
    migrateGentle(ini,L".settings.ini");
    migrateGentle(ini,L".state.ini");
    wcscpy(sep+1,L"Gentle.ini");
    if(GetFileAttributesW(ini)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND){
        wchar_t old[4096];wcscpy(old,ini);
        wcscpy(wcsrchr(old,L'\\')+1,L"PressureKeys.ini");
        CopyFileW(old,ini,TRUE);
        if(GetFileAttributesW(ini)==INVALID_FILE_ATTRIBUTES)wcscpy(sep+1,L"AnalogueKeys.ini");

    }
    if(GetFileAttributesW(ini)==INVALID_FILE_ATTRIBUTES){note("GK1000: missing Gentle.ini beside Gentle.asi");return false;}
    walkKey=modifier(L"Walking");driveKey=modifier(L"Driving");
    if(!walkKey||!driveKey)return false;
    assist=option(L"Driving",L"EngineStartAssist",1,0,1)!=0;
    walkFloor=option(L"Walking",L"MinimumPressure",21,1,21);
    kayakNative=option(L"Kayak",L"NativeForward",1,0,1);
    kayakTrim=option(L"Kayak",L"FullStickTrim",47,0,100);
    kayakSlowPressure=option(L"Kayak",L"SlowPressure",65,51,100);
    fastEntry=option(L"Walking",L"SprintMinimum",21,21,79);
    walkToggle=GetPrivateProfileIntW(L"Walking",L"Toggle",1,ini)==1;
    if(GetPrivateProfileIntW(L"Walking",L"Enabled",1,ini))
        settings.walk=option(L"Walking",L"Pressure",40,1,WALK_MAX);
    if(GetPrivateProfileIntW(L"Driving",L"Enabled",1,ini)){
        toggleMode=GetPrivateProfileIntW(L"Driving",L"Toggle",1,ini)==1;
        settings.gas=pct(L"Driving",L"ThrottlePressure",50);
        startPct=pct(L"Driving",L"StartPressure",50);
        rampMs=GetPrivateProfileIntW(L"Driving",L"RampMilliseconds",0,ini);
        if(rampMs<0||rampMs>15000)rampMs=2000;
        settings.brake=pct(L"Driving",L"BrakePressure",65);
        settings.inverse=false;
    }
    toggleKey=option(L"Steering",L"ToggleVK",191,1,254);
    lessKey=option(L"Steering",L"DecreaseVK",188,1,254);
    moreKey=option(L"Steering",L"IncreaseVK",190,1,254);
    steerEnabled=option(L"Steering",L"Enabled",1,0,1)&&toggleKey!=lessKey&&toggleKey!=moreKey&&lessKey!=moreKey;
    defaultLimit=limit=60;
    if(limit<25)limit=defaultLimit=25;
    tapMs=option(L"Steering",L"TapMilliseconds",70,0,300);
    fullMs=option(L"Steering",L"FullLockRampMilliseconds",100,10,500);
    steerStep=option(L"Steering",L"StepPercent",5,1,50);
    int legacy=option(L"Adjustment",L"WheelStep",4,0,20);
    wheelStep=option(L"Adjustment",L"WheelStepPercent",legacy==2?4:legacy,0,20);
    middleReset=option(L"Adjustment",L"MiddleClickReset",1,0,1)!=0;
    options();
    wchar_t left[8]={0};
    GetPrivateProfileStringW(L"Minigame",L"LeftKey",L"X",left,8,ini);
    int code=left[0];
    if(code>='a'&&code<='z')code-=32;
    leftKey=(!left[1]&&((code>='A'&&code<='Z')||(code>='0'&&code<='9'))&&
             !strchr("WASDZ",code)&&code!=walkKey&&code!=driveKey)?code:0;
    if(!leftKey)note("GK1000: invalid or conflicting LeftKey, LT meter disabled");
    holdMs=option(L"Minigame",L"HoldMilliseconds",250,100,1500);
    fullTravel=option(L"Minigame",L"FullTravel",450,30,10000);
    enabledMeter=option(L"Minigame",L"Enabled",1,0,1)&&
        (walkKey!='Z'||walkToggle)&&(driveKey!='Z'||toggleMode);
    loadPanel();loadTunes();disabled=!bootEnabled;
    linked=true;syncBrake(&defaults);syncBrake(&settings);
    restoreModes(GetPrivateProfileIntW(L"Last",L"Modes",3,statePath));
    guard=option(L"Interface",L"ShopGuard",1,0,1)!=0;
    return true;
}
static bool key(int k){return GetAsyncKeyState(k)<0;}
static bool focused(void){
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    return pid==GetCurrentProcessId();
}
#endif
static bool resolve(const char *s,uint64_t *id){
    vise_status_t status=h->resolve_native_name(h->ctx,view(s),id);
    if(status!=VISE_OK)*id=0;
    return *id!=0;
}
#include "gym_events.h"
#include "pad_filter.h"
static bool prepareInput(void){
    vise_target_image_info_v1 img={.size=sizeof img};
    vise_status_t status=h->target_image(h->ctx,&img);
    if(status!=VISE_OK||img.build.len!=7||!img.build.data||memcmp(img.build.data,"1.0.2.1",7))return false;
    imageBase=img.base_address;
    if(guard&&(!imageBase||imageBase>0x7ffff0000000ULL||(img.image_size!=184995840&&img.image_size!=185020416)||img.coff_timestamp!=0x6AF783D4u)){
        note("GK1000: UI layout mismatch; no UI memory reads performed");return false;
    }
    if(!resolve("HUD::IS_PAUSE_MENU_ACTIVE",&pauseId))
        note("GK1000: pause query unavailable; Escape, Tab, focus and VISE menu guards active");
    if((!resolve("PED::GET_VEHICLE_PED_IS_IN",&carId)||
       !resolve("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING",&engineId)))
        note("GK1000: engine query unavailable, using first-pull assist");
    bool carOK=resolve("PED::IS_PED_IN_ANY_VEHICLE",&vehicle);
    bool pedOK=resolve("PLAYER::PLAYER_PED_ID",&ped);
    if(!carOK||!pedOK)return false;
    bool ok=startPad(&img);
    if(ok)installGymEvents();
    return ok;
}
static bool prepare(void){
    static bool warned;
    bool ok=prepareInput();
    if(!ok&&!warned&&h->log){
        warned=true;
        h->log(h->ctx,VISE_LOG_WARN,view("Gentle: input setup failed. Check game build and VISE hook support."));
    }
    return ok;
}
typedef struct {uint64_t lo,hi;} Pair;
static bool call(uint64_t id,unsigned n,uint64_t a,uint64_t b,uint64_t c,Pair *out){
    vise_native_ctx_v1 ctx={.size=sizeof ctx,.arg_count=n,.args={a,b,c}};
    vise_status_t rc=h->invoke_native(h->ctx,id,&ctx);
    if(rc!=VISE_OK){
        stop("Native unavailable");return false;
    }
    *out=(Pair){ctx.returns[0],ctx.returns[1]};return true;
}
#if !defined(TEST) || defined(TEST_PANEL)
#include "live_hud.h"
#endif
#ifndef TEST
#include "hud.h"
#else
static int testGaugeY[2];
static float testGaugeAlpha[2];
static void meterHUD(unsigned pct,int lt,const char *role,float alpha,uint64_t now){
    testGaugeY[lt]=hudBottom;testGaugeAlpha[lt]=alpha;
}
static unsigned testGymFill;
static void gymHUD(unsigned pct,uint64_t now){testGymFill=pct;char text[64];gymCaption(text,sizeof text);}
static void saveChanges(void){dirty=modesDirty=false;}
static void render(Input i,uint64_t now){char b[64];caption(b,sizeof b,i,now);}
#endif
#include "gesture.h"
#include "start.h"
static void off(void){
    cancelGesture();
    bypassed=false;steering=false;locked=false;clearSteer();
    if(active)note("GK1000: off");
    suspended=false;clearTicks=0;active=false;context=0;ramp.running=false;
    controls((Input){0},false,false,false,0);
}
static bool focusLost;
static unsigned walkLimit,gasLimit,brakeLimit;
static int navMode=1;
#include "preferences.h"
#include "menu.h"
#include "gym.h"
#include "navigation.h"
#include "activities.h"
#include "cycle.h"
#include "signals.h"
#include "idle.h"

static bool sailTick;
static void processInput(uint64_t now){
    // One attempt per paired press. Releasing only fire while aiming
    // must not repeat native detection for every single shot.
    static bool pairConsumed;
    if(!key(1)&&!key(2))pairConsumed=false;
    bool paired=key(1)&&key(2)&&!pairConsumed;
    if(paired)pairConsumed=true;
    bool middle=key(resetKey);
    bool clicked=((atomic_exchange(&middleEvent,false)&&resetKey==4)||middle)&&!middleWasDown;
    middleWasDown=middle;
    if((dirty||modesDirty)&&now-changed>=700)saveChanges();
    bool emergency=focused()&&key(17)&&key(16)&&key('P');
    static bool emergencyHeld;
    static unsigned detachTries;
    if(emergency&&!emergencyHeld){
        sportsDisabled=true;revalidate=true;poolOff();flushWheel();cancelGesture();
        if(opened)finishMenu();
        closeGuard=false;atomic_store(&blockPanelTriggers,false);
        if(mouseOn){endMouse();mouseOn=false;}
        atomic_store(&clickEvent,false);atomic_store(&middleEvent,false);
        detachTries=8;
        note("GK1000: sports disabled, mouse observer reset");
        showOff("SPORTS DISABLED",now);
    }
    emergencyHeld=emergency;
    if(sportsDisabled&&rightInstalled&&detachTries){
        detachTries--;
        if(h->unregister_hook(h->ctx,rightHandle)==VISE_OK){
            rightInstalled=false;note("GK1000: right stick hook removed");
        }else if(!detachTries)note("GK1000: right stick hook busy, native pass-through only");
    }
    if(emergency){render((Input){0},now);return;}
    if(failed)return;
    if(gymManual&&(now>=manualUntil||key(27)||!focused()))gymManual=false;
    bool pk=key(poolKey),pt=pk&&!poolPrev;poolPrev=pk;
    if(settingsInput(now)){masterPending=false;return;}
    if(!sportsAllowed||sportsDisabled||key(18)||key(17)||key(91)||key(92))pt=false;
    if(poolLive&&!golfLive&&pt&&key(16)&&focused()){
        placing=!placing;autoPlace=false;shiftTap=false;releasePoolMouse();poolIdle=now+180000;pt=false;
    }
    if(poolLive&&focused()&&(pt||key(27)||key(8))){
        bool golf=golfLive;
        poolOff();flushWheel();cancelGesture();
        showOff(golf?"GENTLE GOLF OFF":"GENTLE POOL OFF",now);
        render((Input){0},now);return;
    }
    bool sk=steerEnabled&&steerAllowed&&key(toggleKey),st=sk&&!steerPrev;
    steerPrev=sk;
    bool wk=key(walkKey),dk=key(driveKey);
    bool wt=wk&&!prevWalk,dtap=dk&&!prevDrive;
    prevWalk=wk;prevDrive=dk;
    bool z=enabledMeter&&pressureAllowed&&key(rtKey), rising=z&&!zWasDown;
    bool x=enabledMeter&&pressureAllowed&&leftKey&&key(leftKey),xRise=x&&!xWasDown;
    xWasDown=x;zWasDown=z;
    // Pause outputs without changing any active mode. Discard partial taps.
    if(!focused()){
        masterPending=false;
        if(!focusLost){
            focusLost=true;
            offText=NULL;
            cancelGesture();
            clearSteer();
            controls((Input){0},false,false,false,0);
            ramp.running=false;
            if(active||steeringWanted)note("GK1000: focus lost, modes retained");
        }
        return;
    }
    if(focusLost){
        focusLost=false;
        wt=dtap=st=rising=xRise=clicked=pt=false;
        flushWheel();wheelDelta=0;
        if(active||steeringWanted)note("GK1000: focus restored, modes retained");
    }
    bool zRise=rising;
    if(now>=offUntil)offText=NULL;
    if(!key(1)&&!key(2))requireRelease=false;
    bool gymKey=(wt||zRise)&&(!sharedZ||(key(1)&&key(2)));
    bool gymTry=gymAllowed&&(gymLive||gymManual||gymKey||(gymAuto&&(paired||(exerciseUntil&&(wheelNotches||(key(1)&&key(2)))))));
    bool probeRide=(cycleEnabled||kayakEnabled)&&(cycleLive||rideOverride||key(forwardKey)||key(cycleBrakeKey)||key(cycleJumpKey));
    bool probeSwim=swimMode&&buttonReady&&(key(bypassKey)||atomic_load(&swimCommand));
    if(sharedZ&&!masterOn&&!masterPending&&!wt&&!st&&!steeringWanted&&!offText&&!sigLit)return;
    if(!sigNext&&!atomic_load(&sigGate)&&!sigLit&&!tauntHeld()&&!sigTap&&!sigEdge&&!navArrow&&!navContext&&!masterPending&&!idleOwn&&!idleHeld()&&!probeSwim&&!probeRide&&!poolLive&&!pt&&!gymTry&&!offText&&!(driveWanted&&driveAllowed)&&!(walkWanted&&walkAllowed)&&!(steeringWanted&&steerAllowed)&&!st&&!pending&&!meter&&!rising&&!xRise&&!active&&!wt&&!dtap&&!settings.inverse&&!suspended)return;

    int32_t menu=0;
    if(h->is_menu_open(h->ctx,&menu)!=VISE_OK){off();return;}
    if(menu||key(27)){masterPending=false;cancelGesture();yieldUI(PAUSED);return;}
    if(!ped&&!prepare()){stop("GK1000: unsupported build or missing context natives; disabled");return;}
    Pair p,v;
    if(pauseId){
        if(!call(pauseId,0,0,0,0,&v))return;
        if((uint32_t)v.lo){masterPending=false;cancelGesture();yieldUI(PAUSED);return;}
    }
    checkQuick=(sigEnabled&&((sigEnabled==2&&tauntHeld())||sigHeld||sigTap||sigEdge))|| (navMode&&rightInstalled&&(wheelNotches||navArrow||navContext==1)&&radioHeld());
    enum Screen ui=guard?interfaceState():WORLD;
    if(ui!=WORLD)offText=NULL;
    bool masterChanged=false;
    if(sharedZ){
        bool canToggle=(ui==WORLD||gymLive||poolLive||idleOwn||(!masterOn&&ui==MODAL))&&ui!=SHOP&&!key(9);
        if(!canToggle)masterPending=false;
        if(wt&&canToggle){masterPending=true;masterAt=now;}
        if((z&&x)||(meter&&wk))masterPending=false;
        if(masterPending&&!wk){
            masterPending=false;
            if(now-masterAt<(unsigned)holdMs&&!meter){
                masterOn=!masterOn;modesChanged(now);masterChanged=true;
                walkWanted=driveWanted=masterOn;
                cancelGesture();locked=false;flushWheel();wheelDelta=0;
                if(!masterOn){
                    if(idleOwn||idleSince)idleRelease();
                    cycleStop();gymCancel();gymManual=false;poolOff();
                    atomic_store(&swimCommand,0);
                    active=false;bypassed=false;ramp.running=false;
                    controls((Input){0},false,false,false,0);
                }
                showOff(masterOn?"ASSISTS ON":"ASSISTS OFF",now);
                note(masterOn?"GK1000: master on":"GK1000: master off");
            }
        }
        if(!masterOn){
            if((st||(steerAllowed&&steeringWanted))&&ui==WORLD&&!key(9)&&call(ped,0,0,0,0,&p)&&(p.lo||p.hi)&&call(vehicle,5,p.lo,p.hi,0,&v)){
                bool riding=v.lo!=0;
                if(riding&&st){steeringWanted=!steeringWanted;modesChanged(now);clearSteer();steerShown=steeringWanted?now:0;
                    if(!steeringWanted)showOff("GENTLE STEERING OFF",now);}
                steering=riding&&steerAllowed&&steeringWanted;
                optionalNatives();chooseVehicle(p,riding);
                if(steering){
                    atomic_store(&flightPitch,airborne);steerTick(now);}
            }else steering=false;
            render((Input){0},now);return;
        }
        wt=dtap=false;
    }
    menuWheel(ui,now);
    if(idleOwn){
        // A pose can itself suppress world controls. Keep monitoring the
        // toggle and movement even when the game reports a modal state.
        if(!idleMode||idleInterrupt()||ui==SHOP||ui==PAUSED||
           !cycleRead(ped,(Pair){0},0,0,&p)||!sameRide(p,idlePed)||
           !cycleRead(vehicle,p,5,0,&v)||v.lo){
            note(idleInterrupt()?"GK1000: interrupt key":ui==SHOP||ui==PAUSED?"GK1000: shop or pause":"GK1000: player or vehicle context changed");
            idleRelease();idleSpent=idleHeld();
        }else{
            idleTick(p,now);
            if(idleOwn)return;
        }
    }
    if(poolInput(ui,now,pt,clicked))return;
    if(gymLive&&gymKey){
        masterPending=false;
        gymExit(now);cancelGesture();locked=false;
        showOff("GENTLE GYM OFF",now);
        render((Input){0},now);return;
    }
    if(gymTry&&!navContext){
        static bool probed;
        if(!probed&&!exerciseUntil){
            probed=true;
            resolve("PAD::IS_CONTROL_ENABLED",&controlsId);
            if(!resolve("SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH",&gymThreads))
                resolve("SCRIPT::_GET_NUMBER_OF_REFERENCES_OF_SCRIPT_WITH_NAME_HASH",&gymThreads);
        }
        if((exerciseUntil||gymLive||gymKey||gymManual||controlsId||gymThreads)&&gymInput(ui,now,gymKey)){masterPending=false;return;}
        if(paired&&!gymLive&&!controlsId&&!gymThreads){
            static bool reported;
            if(!reported){reported=true;note("Gentle Gym: paired input without exercise event or legacy controls");}
        }
    }

    if(enabledMeter&&pressureAllowed&&(ui==WORLD||ui==MODAL)&&!key(9)){
        bool tap=pressureInput(ui==MODAL,z,x,zRise,xRise,clicked,now);
        if(ui==MODAL){yieldUI(ui);return;}
        if(walkKey==rtKey)wt=tap;
        if(driveKey==rtKey)dtap=tap;
        if(meter){ramp.running=false;return;}
        if(pending)wheelDelta=0;
    }else cancelGesture();
    if(yieldUI(ui))return;
    if(pending&&!active&&!steering)return;
    // Tab alone only yields while held. Detected menus above take priority.
    if(key(9)){
        controls((Input){0},false,false,false,0);
        ramp.running=false;
        return;
    }
    if(!call(ped,0,0,0,0,&p)||!(p.lo||p.hi)||
       !call(vehicle,5,p.lo,p.hi,0,&v)){off();return;}
    bool car=(uint32_t)v.lo!=0;
    if(!car){sigLit=sigNext=0;leaveVehicle();cycleDismount();}
    optionalNatives();
    // Check for swimming only on a sprint request or while releasing one.
    if(!car&&idleHeld()&&!idleTicked&&ui==WORLD&&!gymLive&&!meter&&!pending&&!idleInterrupt())
        idleTick(p,now);
    if(!car&&probeSwim&&pedFlag(swimId,p)){
        if(!swimHeld&&key(bypassKey)){
            note(swimMode==1?"GK1000: underwater LS":swimMode==2?"GK1000: underwater A":"GK1000: underwater forward");
        }
        swimTicked=true;
        atomic_store(&swimCommand,(now<<8)|(unsigned)swimMode);
        if(key(bypassKey)){
            swimHeld=true;
            controls((Input){0},false,false,false,0);
            return;
        }
    }
    chooseVehicle(p,car);

    unsigned current=car?2:1;
    if(context&&context!=current){
        off();
        offText=NULL;
        wt=dtap=false;
    }
    steering=car&&steerAllowed&&steeringWanted;
    if(car&&st){steeringWanted=!steeringWanted;modesChanged(now);steering=steeringWanted;clearSteer();steerShown=steering?now:0;note(steering?"GK1000: steering on":"GK1000: steering off");}
    if(car&&st){
        offText=NULL;
        if(!steering)showOff("GENTLE STEERING OFF",now);
    }
    if(car&&steering)steerTick(now);
    if(car&&cycleInput(p,now,clicked,ui==WORLD))return;
    if(car)sigInput(p,ui,now);
    if(car&&terrain==WATER&&ui==WORLD&&buttonReady&&key(32)&&!sailFocusHeld()&&!quickVisible&&
       !opened&&!closeGuard&&!meter&&!poolLive&&!gymLive&&!focusLost&&!key(9)){
        Pair boat;
        sailTick=sigChecked||sigDriver(p,&boat);
    }
    if(!(car?settings.gas:settings.walk))wt=dtap=false;
    bool edge=sharedZ?masterChanged:(car?dtap:wt);
    bool toggle=sharedZ||(car?toggleMode:walkToggle);
    bool prior=car?driveWanted:walkWanted;
    bool on=sharedZ?masterOn:toggle?(edge?!prior:prior):(car?dk:wk);
    if(!(car?settings.gas:settings.walk))on=false;
    if(!sharedZ&&toggle&&edge)modesChanged(now);
    if(!car&&walkToggle)walkWanted=on;
    if(car&&toggleMode)driveWanted=on;
    bool allowed=car?driveAllowed:walkAllowed;
    if(!allowed)on=false;
    if(allowed&&toggle&&edge){
        offText=NULL;
        if(!on)showOff(!car?"GENTLE WALK OFF":terrain==WATER?"GENTLE SAIL OFF":terrain==AIR?"GENTLE FLIGHT OFF":"GENTLE DRIVE OFF",now);
    }
    if(!on&&!steering){
        off();
        if(offText)render((Input){0},now);
        return;
    }
    context=current;
    if(active!=on){note(!on?"GK1000: off":car?"GK1000: drive":"GK1000: walk");}
    active=on;
    Input i={car,!car&&on,car&&on,key(forwardKey),key(leftMove),key(backKey),key(rightKey),car?driveBypassHeld():key(bypassKey)};

    atomic_store(&flightPitch,airborne&&steering);
    controls(i,!car,key(minusKey),key(plusKey),now);
    if(on){
        if(toggle&&edge){feedback=car?GAS:WALK;shownAt=now;}
        consumed=true;
        if(!car&&i.shift&&(wheelDelta||(clicked&&middleReset))){
            sprintPct=clicked&&middleReset?100:sprintPct+wheelDelta;
            if(sprintPct<1)sprintPct=1;
            if(sprintPct>100)sprintPct=100;
            if(clicked&&middleReset)flushWheel();
            feedback=SPRINT;dirty=true;shownAt=changed=now;
        }else if(!car&&clicked&&middleReset){
            settings.walk=defaults.walk;
            feedback=WALK;dirty=true;shownAt=changed=now;
            flushWheel();
            note("GK1000: walk default restored");
        }else if(car&&clicked&&middleReset&&active){
            settings.gas=defaults.gas;
            settings.brake=defaults.brake;
            syncBrake(&settings);
            ramp.running=false;
            feedback=GAS;dirty=true;shownAt=changed=now;
            flushWheel();
            note("GK1000: driving defaults restored");
        }else if(wheelDelta){
            int *amount=car?&settings.gas:&settings.walk;
            *amount=car?adjusted(*amount,wheelDelta):walkValue(*amount+wheelDelta);
            if(car)syncBrake(&settings);
            feedback=car?GAS:WALK;dirty=true;shownAt=changed=now;
        }
    }
    bool bypass=car&&on&&i.shift;
    if(bypassed&&!bypass&&car&&on){feedback=GAS;shownAt=now;}
    bypassed=bypass;
    if(bypass){gasLimit=brakeLimit=100;ramp.running=false;}
    else if(car&&on){
        Settings actual=settings;actual.gas=gasAt(settings.gas);
        gasLimit=rampMs?rampPercent(&ramp,actual,i,now,startPct,rampMs):actual.gas;
        gasLimit=startCap(p,gasLimit,i,now);
        brakeLimit=settings.brake;
    }else if(on)walkLimit=settings.walk;
    if(steerShown==now||shownAt==now)offText=NULL;
    render(i,now);
}
#include "power.h"
static void tickBody(void *user,double dt){
    (void)user;(void)dt;
    uint64_t now=GetTickCount64();
    gymEvents(now);
    if(powerInput(now)){exerciseUntil=0;return;}
    walkLimit=gasLimit=brakeLimit=0;
    navListening=radioFallback=false;
    navArrow=radioArrowEdge();
    cycleRideValid=false;sigSample();if(focusLost||atomic_load(&windowLost))sigTap=sigEdge=0;
    if(navArrow&&(!navMode||!radioHeld()))navArrow=0;
    pressureTicked=consumed=steerValid=false;
    gaugeCeiling=hudBottom;
#ifdef TEST
    testGaugeAlpha[0]=testGaugeAlpha[1]=0;
#endif
    wheelDelta=scroll();
    gymChecked=poolTicked=false;
    // The script thread can be paused for the entire Alt-Tab cycle.
    if(atomic_exchange(&windowLost,false)){
        revalidate=true;
        cancelGesture();
        poolOff();flushWheel();focusLost=true;
        if(opened)finishMenu();
        atomic_store(&clickEvent,false);atomic_store(&middleEvent,false);
        if(mouseOn){endMouse();mouseOn=false;}
    }
    sailTick=false;
    idleTicked=cycleTicked=swimTicked=false;processInput(now);
    atomic_store(&sailUntil,sailTick?now+135:0);
    if(sigLit&&(!sigEnabled||(sharedZ&&!masterOn)))cancelIndicators();
    if(!sigChecked){
        sigNext=sigTap=0;atomic_store(&sigGate,0);
    }
    atomic_store(&idleCtrlUntil,idleOwn?now+130:0);
    if(!idleTicked){
        if(idleOwn)note("GK1000: idle input suspended");
        if(idleOwn||idleSince)idleRelease();
        idleSpent=idleHeld();
    }
    if(!swimTicked)atomic_store(&swimCommand,0);
    if(swimHeld&&(!swimTicked||!key(bypassKey))){
        swimHeld=false;
    }
    if(!cycleTicked&&cycleLive)cycleStop();
    if(!poolTicked&&poolLive)poolOff();
    if(!steerValid)atomic_store(&flightPitch,false);
    if(extraSave&&now>=extraSave){saveExtras();extraSave=0;}
    if(!gymChecked&&gymLive){
        gymManual=false;
        gymCancel();
    }
    if(gymSaveAt&&(!gymLive||now>=gymSaveAt)){saveGym();gymSaveAt=0;}
    if(!pressureTicked&&(pending||meter||pressures[0].fade||pressures[1].fade))cancelGesture();
    if(hudEnabled&&pressureTicked&&(meter||pressures[0].fade>now||pressures[1].fade>now)){
        int base=hudBottom;hudBottom=gaugeCeiling;drawPressures(now);hudBottom=base;
    }
    if(!steerValid)clearSteer();
    if(!navListening||failed)leftSince=0;
    if(!navListening||failed||(navContext==1&&!quickVisible&&!radioFallback))cancelNav();
    bool listen=!failed&&(pending||navListening||(consumed&&(wheelStep||kayakLive||meter||opened||gymLive||poolLive)));
#ifndef TEST
    if(listen&&(!mouseOn||revalidate))mouseOn=startMouse();
#else
    if(listen&&!mouseOn)mouseOn=startMouse();
#endif
    if(!listen){if(mouseOn)endMouse();mouseOn=false;flushWheel();}


    if(failed)cancelGesture();

    if(opened||closeGuard)publish(0,0,0,0);
    else if(gymOwned&&installed)publish(now,0,101+gymPressure,101+gymPressure);
    else if(meter&&installed)publish(now,0,pressures[0].live?101+pressures[0].pct:0,pressures[1].live?101+pressures[1].pct:0);
    else if(!focusLost&&active&&!failed&&!suspended&&installed)publish(now,walkLimit,gasLimit,brakeLimit);
    else publish(0,0,0,0);
}
#ifndef TEST
#include "activation.h"
static Activation wake;
static bool activateClassic(void){
    if(wake.started)return true;
    bool front=focused();
    bool pressed=front&&(menuHeld()||key(forwardKey)||key(backKey)||key(leftMove)||key(rightKey)||
        key(walkKey)||key(driveKey)||key(poolKey)||key(toggleKey)||
        (powerKey==POWER_CHORD?(key(17)&&key(16)&&key('G')):key(powerKey)));
    if(!wakeOnInput(&wake,front,pressed))return false;
    setupOverlay();
    if(!registeredOverlay&&h->log)h->log(h->ctx,VISE_LOG_WARN,view("Gentle: HUD registration failed. Check VISE overlay support."));
    // Preserve a short menu press until the first overlay callback.
    pendingMenu=menuHeld()&&registeredOverlay;
    menuDeadline=GetTickCount64()+2000;
    return true;
}
#endif
static void VISE_CALL tick(void *user,double dt){
#ifndef TEST
    if(preferOverlay){
        primeFonts(GetTickCount64());
        if(!activateClassic())return;
    }
    startLive(GetTickCount64());
#endif
    tickBody(user,dt);
#ifndef TEST
    finishLive();
#endif
}
#ifndef TEST
VISE_PLUGIN_ENTRY(const vise_host_api_v1 *host,vise_plugin_info_v1 *info){
    if(!vise_host_compatible(host))return VISE_ERR_ABI_MISMATCH;
    if(!info||!host->target_image||!host->resolve_native_name||!host->invoke_native||
        !host->is_menu_open||!host->register_tick||!host->unregister_tick)return VISE_ERR_INVALID_ARG;
    h=host;
    // Preserve proven sprite rendering on Native, prefer the shared overlay elsewhere.
    preferOverlay=GetModuleHandleW(L"tequila_native.dll")==NULL;
    if(!configure()){note("GK1000: disabled, invalid INI");return VISE_ERR_INVALID_ARG;}
    *info=(vise_plugin_info_v1){sizeof(*info),VISE_ABI_MAJOR,VISE_ABI_MINOR,view("Gentle"),view("1.1.2-rc1"),view("Gentle")};
    vise_status_t status=h->register_tick(h->ctx,tick,NULL,&sub);
    if(status==VISE_OK&&!preferOverlay)setupOverlay();
    return status;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1 *host){
    atomic_store(&panelLookUntil,0);stopOverlay();disabled=true;cancelIndicators();
    publish(0,0,0,0);
    idleRelease();atomic_store(&swimCommand,0);cycleStop();closePointer();
    if(opened)savePanel();
    if(gymSaveAt)saveGym();
    if(extraSave)saveExtras();
    poolOff();
    cancelGesture();shutdownMouse();clearSteer();
    if(host&&host==h){h->unregister_tick(h->ctx,sub);saveChanges();h=NULL;}
}
#endif
