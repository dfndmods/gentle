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
    initialPositions(option(L"Walking",L"InitialPressure",settings.walk,21,100),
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
    limit=GetPrivateProfileIntW(L"Last",L"Steering",limit,readPath);
    if(limit<25)limit=25;
    if(limit>100)limit=defaultLimit;
    if(limit==100&&!GetPrivateProfileIntW(L"Last",L"SteeringV14",0,readPath))limit=60;
    if(swscanf(buf,L"%d,%d,%d",&w,&g,&b)==3){
        if(settings.walk&&w>=1&&w<=100)settings.walk=walkValue(w);
        if(settings.gas&&g>=5&&g<=100)settings.gas=g;
        if(settings.brake&&b>=5&&b<=100)settings.brake=b;
        syncBrake(&settings);
    }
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
    wchar_t buf[96];swprintf(buf,96,L"%d,%d,%d",settings.walk,tunes[LAND].gas,mappedPressure(tunes[LAND].gas,tunes[LAND].brakeLo,tunes[LAND].brakeHi));
    if(!WritePrivateProfileStringW(L"Last",L"Values",buf,statePath))note("GK1000: could not save adjustments");
    swprintf(buf,96,L"%d",tunes[LAND].steer);
    if(!WritePrivateProfileStringW(L"Last",L"Steering",buf,statePath))note("GK1000: steering save failed");
    else WritePrivateProfileStringW(L"Last",L"SteeringV14",L"1",statePath);
}
