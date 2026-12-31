static wchar_t statePath[4096];
static bool remember;
static int option(const wchar_t *group,const wchar_t *key,int def,int low,int high){
    int v=GetPrivateProfileIntW(group,key,def,ini);
    return v>=low&&v<=high?v:def;
}
static int trimKey(const wchar_t *key,int def){
    wchar_t name[32];
    GetPrivateProfileStringW(L"Adjustment",key,L"",name,32,ini);
    if(!_wcsicmp(name,L"Minus"))return VK_OEM_MINUS;
    if(!_wcsicmp(name,L"Equals"))return VK_OEM_PLUS;
    if(!_wcsicmp(name,L"NumMinus"))return VK_SUBTRACT;
    if(!_wcsicmp(name,L"NumPlus"))return VK_ADD;
    return def;
}
static void options(void){
    sigEnabled=2;
    sigMs=option(L"Indicators",L"TapMs",220,80,400);
    sigReverse=option(L"Indicators",L"ReverseSides",0,0,1);
    tauntKey=option(L"Indicators",L"TauntVK",0,0,255);
    linked=option(L"Driving",L"LinkedBrake",1,0,1);
    syncBrake(&settings);
    initialPositions(option(L"Walking",L"InitialPressure",settings.walk,1,WALK_MAX),
                     option(L"Driving",L"InitialPressure",settings.gas,5,100));
    wcscpy(statePath,ini);wcscpy(wcsrchr(statePath,L'\\')+1,L"Gentle.state.ini");
    minusKey=trimKey(L"DecreaseKey",VK_OEM_MINUS);
    plusKey=trimKey(L"IncreaseKey",VK_OEM_PLUS);
    if(plusKey==minusKey){minusKey=VK_OEM_MINUS;plusKey=VK_OEM_PLUS;}
#define AD(k,d,l,h) option(L"Adjustment",L##k,d,l,h)
    step=AD("StepPercent",5,1,50);
    resetMs=AD("ResetHoldSeconds",1,1,10)*1000;
    remember=AD("Remember",1,0,1);
#define HUD(k,d,l,h) option(L"HUD",L##k,d,l,h)
    hudEnabled=HUD("Enabled",1,0,1);
    opacity=HUD("Opacity",70,1,100);
    scale=HUD("GentleScale",100,50,175);

    showPressure=HUD("ShowPressure",1,0,1);
    fadeMs=HUD("FeedbackMilliseconds",HUD("FadeDuration",0,0,20)*1000,0,20000);
    if(fadeMs<350)fadeMs=2000;
    if(!remember)return;
    wchar_t buf[96];int w,g,b;
    wchar_t readPath[4096];
    wcscpy(readPath,statePath);
    if(GetFileAttributesW(readPath)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND)
        wcscpy(wcsrchr(readPath,L'\\')+1,L"PressureKeys.state.ini");
    if(GetFileAttributesW(readPath)==INVALID_FILE_ATTRIBUTES)
        wcscpy(wcsrchr(readPath,L'\\')+1,L"AnalogueKeys.state.ini");
    GetPrivateProfileStringW(L"Last",L"Values",L"",buf,96,readPath);
    sprintPct=GetPrivateProfileIntW(L"Last",L"Sprint",100,readPath);
    if(sprintPct<81)sprintPct=81;
    if(sprintPct>100)sprintPct=100;
    limit=GetPrivateProfileIntW(L"Last",L"Steering",limit,readPath);
    if(limit<25)limit=25;
    if(limit>100)limit=defaultLimit;
    if(limit==100&&!GetPrivateProfileIntW(L"Last",L"SteeringV14",0,readPath))limit=60;
    if(swscanf(buf,L"%d,%d,%d",&w,&g,&b)==3){
        if(settings.walk&&w>=1&&w<=160){
            if(w>100)settings.walk=WALK_MAX;
            else settings.walk=w>=40?w:walkValue(1+((w-walkFloor)*39+(40-walkFloor)/2)/(40-walkFloor));
        }
        if(settings.gas&&g>=5&&g<=100)settings.gas=g;
        if(settings.brake&&b>=5&&b<=100)settings.brake=b;
        syncBrake(&settings);
    }
    int savedWalk=GetPrivateProfileIntW(L"Last",L"WalkGauge",0,readPath);
    if(settings.walk&&savedWalk>=1&&savedWalk<=175)settings.walk=walkValue(savedWalk);
    int savedSprint=GetPrivateProfileIntW(L"Last",L"SprintGaugeV2",0,readPath);
    sprintPct=savedSprint>=1&&savedSprint<=100?savedSprint:RUN_START+((sprintPct-81)*24+9)/19;
}
#include "vehicles.h"
static void saveChanges(void){
    if(modesDirty){
        modesDirty=false;
        wchar_t mask[8];
        swprintf(mask,8,L"%d",modeBits());
        if(!WritePrivateProfileStringW(L"Last",L"Modes",mask,statePath))
            note("GK1001: toggle save failed");
    }
    if(!dirty)return;
    dirty=false;
    saveTunes();
    if(!remember)return;
    wchar_t buf[96];swprintf(buf,96,L"%d,%d,%d",settings.walk?(int)(walkPressure(settings.walk)*100+.5f):0,tunes[LAND].gas,mappedPressure(tunes[LAND].gas,tunes[LAND].brakeLo,tunes[LAND].brakeHi));
    if(!WritePrivateProfileStringW(L"Last",L"Values",buf,statePath))note("GK1000: could not save adjustments");
    swprintf(buf,96,L"%d",settings.walk);
    WritePrivateProfileStringW(L"Last",L"WalkGauge",buf,statePath);
    swprintf(buf,96,L"%d",sprintPct);
    WritePrivateProfileStringW(L"Last",L"SprintGaugeV2",buf,statePath);
    swprintf(buf,96,L"%d",(int)(sprintPressure(sprintPct)*100+.5f));
    if(!WritePrivateProfileStringW(L"Last",L"Sprint",buf,statePath))note("Gentle: sprint save failed");
    swprintf(buf,96,L"%d",tunes[LAND].steer);
    if(!WritePrivateProfileStringW(L"Last",L"Steering",buf,statePath))note("GK1000: steering save failed");
    else WritePrivateProfileStringW(L"Last",L"SteeringV14",L"1",statePath);
}
