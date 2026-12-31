static bool cycleRideValid;
// The model list is shared by the native runners. Cache by full vehicle
// handle and keep the optional override local to the current ride.
static uint64_t modelId,bicycleId,handId,cycleShown;
static Pair lastRide,brakedRide,profileRide;
static int rideTerrain;
static int detectedRide,cycleState;
static bool cycleTicked,cycleReady,cycleLive,brakeApplied;
static bool sameRide(Pair a,Pair b){return a.lo==b.lo&&a.hi==b.hi;}
static bool cycleRead(uint64_t id,Pair ref,unsigned argc,uint64_t extra,Pair *out){
    if(!id)return false;
    vise_native_ctx_v1 c={.size=sizeof c,.arg_count=argc,.args={ref.lo,ref.hi,extra}};
    if(h->invoke_native(h->ctx,id,&c)!=VISE_OK)return false;
    *out=(Pair){c.returns[0],c.returns[1]};return true;
}
static void releaseBrake(void){
    if(!brakeApplied)return;
    Pair out;
    if(!cycleRead(handId,brakedRide,3,0,&out))note("GK1000: handbrake release unavailable");
    brakeApplied=false;
}
static void cycleStop(void){
    atomic_store(&cycleCommand,0);
    releaseBrake();cycleLive=false;cycleState=0;
}
static void cycleDismount(void){
    profileRide=(Pair){0};cycleStop();lastRide=(Pair){0};detectedRide=rideOverride=0;
}
static int identifyRide(Pair ride){
    Pair m={0},result={0};
    if(!cycleRead(modelId,ride,2,0,&m))return 0;
    uint64_t model=m.lo;
    // Also accept model IDs delivered as two 32-bit words.
    if(!(model>>32)&&m.hi)model|=m.hi<<32;
    const uint64_t bikes[]={0x64c00b97dcd65192ULL,0x80e3e11fe143afd4ULL,
      0xb8a9409bd69c586cULL,0xc6886898e7aae4afULL,0x70d54e4d43616bcbULL,
      0xc90b5928e300da7fULL,0x475005fa83394e3eULL,0x51fe21298ab08763ULL};
    int kind=model==0x590417b30b283c70ULL?2:0;
    for(unsigned j=0;j<sizeof bikes/sizeof *bikes;j++)if(model==bikes[j])kind=1;
    // Older maps may expose the short name hash instead of a model ID.
    if(!(model>>32)){
        const uint32_t shortBikes[]={0xafca1a4fu,0x7324e3d9u,0xf4e1aa15u,0x4339cd69u,0x43779c54u,0x1aba13b5u,0x20898affu,0x4ec25b53u};
        if(model==0xe593f7e3u)kind=2;
        for(unsigned j=0;j<sizeof shortBikes/sizeof *shortBikes;j++)if(model==shortBikes[j])kind=1;
    }
    if(!kind&&model&&cycleRead(bicycleId,(Pair){model,0},1,0,&result)&&result.lo==1)kind=1;
    char msg[120];snprintf(msg,sizeof msg,"GK1000: ride model=%016llx kind=%d",(unsigned long long)model,kind);note(msg);
    return kind;
}
// Some 1.0.2.1 maps expose model queries only. Check once per new ride.
static bool aircraftModel(Pair ride){
    static bool resolved;
    static uint64_t entityModel,planeModel,heliModel;
    if(!resolved){
        resolved=true;
        resolve("ENTITY::GET_ENTITY_MODEL",&entityModel);
        resolve("VEHICLE::IS_THIS_MODEL_A_PLANE",&planeModel);
        resolve("VEHICLE::IS_THIS_MODEL_A_HELI",&heliModel);
    }
    Pair m={0},result={0};
    if(!cycleRead(entityModel,ride,2,0,&m))return false;
    if(!(m.lo>>32))m.lo|=m.hi<<32;
    if(!m.lo)return false;
    return (cycleRead(planeModel,m,1,0,&result)&&result.lo==1)||
           (cycleRead(heliModel,m,1,0,&result)&&result.lo==1);
}
static void chooseVehicle(Pair player,bool riding){
    int next=LAND;
    if(riding){
        Pair ride={0};
        bool valid=cycleRead(rideId,player,2,0,&ride)&&(ride.lo||ride.hi);
        if(!valid||!sameRide(ride,profileRide)){
            bool flying=pedFlag(planeId,player)||pedFlag(heliId,player);
            if(!flying&&valid&&(!planeId||!heliId))flying=aircraftModel(ride);
            rideTerrain=flying?AIR:
                         pedFlag(boatId,player)?WATER:LAND;
            profileRide=valid?ride:(Pair){0};
        }
        next=rideTerrain;
    }else profileRide=(Pair){0};
    airborne=next==AIR;
    if(terrain!=next){
        selectTune(next);clearSteer();ramp.running=false;shownAt=0;
        leaveVehicle();bypassed=false;
    }
}
static bool cycleInput(Pair player,uint64_t now,bool reset){
    if(!cycleEnabled||!buttonReady||airborne)return false;
    if(!cycleReady){
        cycleReady=true;
        resolve("ENTITY::GET_ENTITY_MODEL",&modelId);
        resolve("VEHICLE::IS_THIS_MODEL_A_BICYCLE",&bicycleId);
        resolve("VEHICLE::SET_VEHICLE_HANDBRAKE",&handId);
    }
    Pair ride=profileRide;
    if(!(ride.lo||ride.hi)){
        static bool warned;
        if(!warned)note("GK1000: ride handle unavailable");
        warned=true;
        if(rideOverride!=1&&rideOverride!=2)return false;
        ride=lastRide;
    }
    else cycleRideValid=true;
    if(!sameRide(ride,lastRide)){
        if(lastRide.lo||lastRide.hi)rideOverride=0;
        cycleStop();lastRide=ride;detectedRide=identifyRide(ride);
    }
    int kind=rideOverride?rideOverride:detectedRide;
    if(!kind||kind==3)return false;
    int button=cycleSprint?cycleSprint+5:kind==2?7:6;
    const unsigned hopButtons[]={5,7,3,2};
    unsigned cmd=((button-6)<<8)|((kind==2)?WATER_RIDE:0)|(hopButtons[jumpButton]<<13);
    bool brake=brakeDown(cmd);
    int state=brake?2:pedalDown(cmd)&&key(bypassKey)?1:0;

    if(!cycleLive||state!=cycleState)cycleShown=now;
    if(!cycleLive)note(kind==2?"GK1000: Gentle Cycle kayak":"GK1000: Gentle Cycle bicycle");
    cycleLive=cycleTicked=consumed=true;cycleState=state;
    context=2;active=false;feedback=NONE;bypassed=false;ramp.running=false;
    if(wheelNotches||(reset&&middleReset)){
        cycleSpeed=reset&&middleReset?60:(int)fminf(100,fmaxf(fields[C_SPEED].low,cycleSpeed+wheelNotches*cycleStep));
        cycleShown=now;extraSave=now+650;
    }
    // Keep the native handbrake only for watercraft.
    if(kind==2&&brake&&handId){
        Pair out;
        if(cycleRead(handId,ride,3,1,&out)){brakedRide=ride;brakeApplied=true;}
    }else releaseBrake();
    unsigned triggers=kind==2?BRAKE_LT:bikeBrakeMode==2?(BRAKE_LT|BRAKE_RT):
                      bikeBrakeMode==1?BRAKE_RT:BRAKE_LT;
    cmd|=triggers;
    atomic_store(&cycleCommand,(now<<16)|cmd|cycleSpeed);
#ifndef TEST
    int base=hudBottom;
    if(cycleShown&&now-cycleShown<(unsigned)fadeMs){
        char b[64];snprintf(b,sizeof b,"GENTLE CYCLE   %d%%",cycleSpeed);
        gauge(brake?"GENTLE CYCLE   BRAKE":state?"GENTLE CYCLE   SPRINT":b,
             state?100:cycleSpeed,8,opacity*.01f*fminf(1,(fadeMs-(now-cycleShown))/300.f),now);
        hudBottom-=hudPitch(8);
    }
    render((Input){.vehicle=true},now);hudBottom=base;
#endif
    return true;
}
