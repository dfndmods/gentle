// Only the active profile feeds the existing pressure and steering paths.
enum { LAND, WATER, AIR, VEHICLE_TYPES };
typedef struct { int gas,steer,reset,lo,hi,brakeLo,brakeHi; } VehicleTune;
#define NEW_TUNE {100,60,50,5,100,40,100}
static VehicleTune tunes[VEHICLE_TYPES]={NEW_TUNE,NEW_TUNE,NEW_TUNE};
static int terrain;
static const char *vehicleTitle(void){
    return terrain==AIR?"GENTLE FLIGHT":terrain==WATER?"GENTLE SAIL":"GENTLE DRIVE";
}
static VehicleTune currentTune(void){
    return (VehicleTune){settings.gas,limit,defaults.gas,gasLow,gasHigh,brakeLow,brakeHigh};
}
static void selectTune(int next){
    if(next==terrain)return;
    tunes[terrain]=currentTune();
    terrain=next;
    VehicleTune t=tunes[next];
    if(settings.gas)settings.gas=t.gas;
    limit=t.steer;defaults.gas=t.reset;
    gasLow=t.lo;gasHigh=t.hi;brakeLow=t.brakeLo;brakeHigh=t.brakeHi;
    syncBrake(&defaults);syncBrake(&settings);
}
#ifndef TEST
static VehicleTune lastWritten[VEHICLE_TYPES]={NEW_TUNE,NEW_TUNE,NEW_TUNE};
static const wchar_t *const sections[]={L"Land",L"Sail",L"Flight"};
static void loadTunes(void){
    for(int j=WATER;j<=AIR;j++){
        wchar_t buf[96];
        VehicleTune t;
        GetPrivateProfileStringW(sections[j],L"Profile",L"",buf,96,statePath);
        if(swscanf(buf,L"%d,%d,%d,%d,%d,%d,%d",&t.gas,&t.steer,&t.reset,&t.lo,&t.hi,&t.brakeLo,&t.brakeHi)!=7)continue;
        if(t.gas<5||t.gas>100||t.steer<25||t.steer>100||t.reset<5||t.reset>100||
           t.lo<5||t.hi>100||t.lo>t.hi||t.brakeLo<5||t.brakeHi>100||t.brakeLo>t.brakeHi)continue;
        if(!remember){t.gas=100;t.steer=60;}
        tunes[j]=lastWritten[j]=t;
    }
}
static void saveTunes(void){
    tunes[terrain]=currentTune();
    for(int j=WATER;j<=AIR;j++){
        VehicleTune t=tunes[j];
        if(!remember){t.gas=100;t.steer=60;}
        if(!memcmp(&t,&lastWritten[j],sizeof t))continue;
        wchar_t buf[96];
        swprintf(buf,96,L"%d,%d,%d,%d,%d,%d,%d",t.gas,t.steer,t.reset,t.lo,t.hi,t.brakeLo,t.brakeHi);
        if(WritePrivateProfileStringW(sections[j],L"Profile",buf,statePath))lastWritten[j]=t;
        else note("Gentle: vehicle profile save failed");
    }
}
#endif
