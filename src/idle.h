// VISE 1.0.2.1. Scenario IDs from the VISE Menu scenario catalogue.
// Probe once per deliberate hold, use ordinary in-place scenarios only.
typedef struct {float x,y,z,pad;} IVec;
typedef struct {IVec pos,normal;Pair entity;bool hit;} IHit;
enum {ICoord,IFwd,ISpeed,IHeading,IProbe,IResult,ICar,IHuman,IFoot,IFall,IRag,
      IDead,ISwim,IAny,IUsing,IStart,IExit,IModel,ICarModel,IStatic,INormal,IMale,INum};
static const char *const idleNames[INum]={
 "ENTITY::GET_ENTITY_COORDS","ENTITY::GET_ENTITY_FORWARD_VECTOR","ENTITY::GET_ENTITY_SPEED",
 "ENTITY::GET_ENTITY_HEADING","SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE",
 "SHAPETEST::GET_SHAPE_TEST_RESULT","ENTITY::IS_ENTITY_A_VEHICLE","ENTITY::IS_ENTITY_A_PED",
 "PED::IS_PED_ON_FOOT","PED::IS_PED_FALLING","PED::IS_PED_RAGDOLL","ENTITY::IS_ENTITY_DEAD",
 "PED::IS_PED_SWIMMING","PED::IS_PED_USING_ANY_SCENARIO","PED::IS_PED_USING_SCENARIO_HASH",
 "TASK::TASK_START_SCENARIO_IN_PLACE_HASH","TASK::CLEAR_PED_TASKS","ENTITY::GET_ENTITY_MODEL",
 "VEHICLE::IS_THIS_MODEL_A_CAR","ENTITY::IS_ENTITY_STATIC","PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT",
 "PED::IS_PED_MALE"};
static uint64_t iid[INum];
static bool idleReady,idleTicked,idleSpent;
static uint64_t idleSince,idleStarted,idleCheck;
static Pair idlePed,idleCar;
static uint32_t idleOwn;
static bool confirmedIdle;
static unsigned missedIdle;
#define I_LEDGE 0x8236B885u
#define I_FEET 0xA581424Fu
#define I_PANEL 0xF4BCF4D1u
#define I_HOOD 0x90CD4BBEu
#define I_WALL 0xC5B2C76Au
#define I_RAIL 0xE947F606u
static bool idleStretch;
#define I_WAIT 0xC6315488u
#define I_STAND 0x219B88D6u
// Base IDs are selected by geometry. Keep incompatible orientations separate.
static uint32_t idleVariant(uint32_t base,uint64_t now,bool fresh){
    // Prop scenarios come last in each row.
    static const uint32_t groups[][12]={
        {I_WAIT,0x240964F6u,I_STAND,0x65591ABBu,0xD9FB3C93u,0x209CE39Du,0x5C7082E0u,0x8EFE1A7Du,0xCFC20DF1u,0x151CCB19u,0xA98783F1u,0x966B6182u},
        {I_WALL,0xBCCE7A16u,0xE1D399ADu,0x289A69E5u},
        {I_PANEL,0x31FCF7D8u,I_WALL,0xBCCE7A16u,0xE1D399ADu,0x289A69E5u},
        {I_LEDGE,I_FEET,0x02C308D1u,0xB3E7E372u},
        {I_HOOD,I_PANEL,0x31FCF7D8u,0xDA9A5D5Du,0x289A69E5u},
        {I_RAIL,0x6BBA8379u,0xB16F0A09u,0xF3343A59u,0x7CCD8C4Eu}
    };
    enum {N=sizeof groups/sizeof groups[0]};
    static unsigned last[N],used[N];
    const unsigned props[N]={2,1,1,1,1,2};
    int mode[N]={standingMode,wallMode,vehicleMode,ledgeMode,vehicleMode,2};
    for(unsigned i=0;i<N;i++)if(groups[i][0]==base){
        unsigned n=0,next=0;
        while(n<12&&groups[i][n])n++;
        if(!idleProps)n-=props[i];
        uint32_t allowed[12];unsigned count=0;
        for(unsigned k=0;k<n;k++){
            uint32_t id=groups[i][k];
            if(!idleStretch&&(id==0x65591ABBu||id==0xD9FB3C93u||id==0xB16F0A09u))continue;
            allowed[count++]=id;
        }
        n=count;
        if(fresh&&mode[i]==1)n=1;
        if(fresh)used[i]=0;
        if(n>1&&last[i]){
            if(shuffleIdle){
                unsigned available=((1u<<n)-1)&~used[i];
                if(fresh||!available){used[i]=0;available=((1u<<n)-1)&~(1u<<(last[i]-1));}
                next=(unsigned)((now^(now>>7))%n);
                while(!(available&(1u<<next)))next=(next+1)%n;
            }else next=last[i]%n;
        }
        used[i]|=1u<<next;last[i]=next+1;
        return allowed[next];
    }
    return base;
}
static bool idleInvoke(int n,vise_native_ctx_v1 *c){
    c->size=sizeof *c;
    return iid[n]&&h->invoke_native(h->ctx,iid[n],c)==VISE_OK;
}
static bool idleFlag(int n,Pair p,bool want){
    int v=0;return gymProbe(iid[n],2,p.lo,p.hi,&v)&&!!v==want;
}
static bool idleFloat(int n,Pair p,float *out){
    Pair r;if(!cycleRead(iid[n],p,2,0,&r))return false;
    memcpy(out,&r.lo,4);return isfinite(*out);
}
static bool idleStill(Pair p){
    float v;return idleFloat(ISpeed,p,&v)&&v>=0&&v<.055f;
}
static bool idleFinite(IVec v){return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z);}
static bool idleVec(int n,Pair p,IVec *v){
    Pair r;if(!cycleRead(iid[n],p,n==ICoord?3:2,1,&r))return false;
    memcpy(v,&r,16);return idleFinite(*v);
}
static IVec offsetIdle(IVec a,IVec f,float forward,float side,float up){
    return (IVec){a.x+forward*f.x-side*f.y,a.y+forward*f.y+side*f.x,a.z+up,0};
}
static bool idleRay(Pair p,IVec a,IVec b,IHit *out){
    vise_native_ctx_v1 r={.arg_count=8,.args={0,0,0,0,UINT32_MAX,p.lo,p.hi,4}};
    memcpy(r.args,&a,16);memcpy(r.args+2,&b,16);
    if(!idleInvoke(IProbe,&r)||!(uint32_t)r.returns[0])return false;
    _Alignas(16) IVec pos={0},normal={0};
    _Alignas(16) Pair entity={0};
    int hit=0;
    vise_native_ctx_v1 t={.arg_count=6,.args={(uint32_t)r.returns[0],(uintptr_t)&hit,
      (uintptr_t)&pos,(uintptr_t)&normal,(uintptr_t)&entity,0}};
    if(!idleInvoke(IResult,&t)||(uint32_t)t.returns[0]!=2)return false;
    *out=(IHit){pos,normal,entity,hit!=0};
    return !hit||(idleFinite(pos)&&idleFinite(normal));
}
static bool idleFixed(Pair e){
    return !(e.lo||e.hi)||(idleFlag(ICar,e,false)&&idleFlag(IHuman,e,false)&&idleFlag(IStatic,e,true));
}

static uint32_t idlePick(Pair p,Pair *car){

    IVec a,f;IHit floor,back;
    if(!idleVec(ICoord,p,&a)||!idleVec(IFwd,p,&f))return 0;
    float len=hypotf(f.x,f.y);
    if(len<.9f||len>1.1f)return 0;
    f.x/=len;f.y/=len;
    if(!idleRay(p,offsetIdle(a,f,0,0,.18f),offsetIdle(a,f,0,0,-1.55f),&floor)||
       !floor.hit||floor.normal.z<.91f||!idleFixed(floor.entity))return 0;
    a.z=floor.pos.z;
    if(!idleRay(p,offsetIdle(a,f,0,0,.79f),offsetIdle(a,f,-.55f,0,.79f),&back))return 0;
    if(back.hit){

        if(back.normal.x*f.x+back.normal.y*f.y<.76f)return 0;
        Pair e=back.entity;
        if((e.lo||e.hi)&&idleFlag(ICar,e,true)){
            IVec vf;Pair m;int ok=0;
            if(!idleStill(e)||!idleVec(IFwd,e,&vf)||!cycleRead(iid[IModel],e,2,0,&m)||
               !gymProbe(iid[ICarModel],1,m.lo,0,&ok)||!ok)return 0;
            float facing=vf.x*f.x+vf.y*f.y;
            if(fabsf(facing)>.55f&&facing<.8f)return 0;
            if(!vehicleMode)return 0;
            *car=e;return facing>=.8f?I_HOOD:I_PANEL;
        }
        IHit upper;
        if(idleFixed(e)&&idleRay(p,offsetIdle(a,f,0,0,1.24f),offsetIdle(a,f,-.55f,0,1.24f),&upper)&&
           upper.hit&&idleFixed(upper.entity)&&upper.normal.x*f.x+upper.normal.y*f.y>.85f&&
           hypotf(upper.pos.x-back.pos.x,upper.pos.y-back.pos.y)<.09f)return wallMode?I_WALL:0;
        return 0;
    }
    // A chest-high face with open space above is a rail candidate.
    IHit front,top;
    if(!idleRay(p,offsetIdle(a,f,0,0,.96f),offsetIdle(a,f,.53f,0,.96f),&front))return 0;
    if(front.hit){

        if(front.normal.x*f.x+front.normal.y*f.y>-.7f)return 0;
        Pair e=front.entity;
        if((e.lo||e.hi)&&idleFlag(ICar,e,true)){
            return 0; // Forward vehicle poses have no reliable arm contact.
        }
        if(!railMode||!idleFixed(e)||!idleRay(p,offsetIdle(a,f,0,0,1.28f),
           offsetIdle(a,f,.53f,0,1.28f),&top)||top.hit)return 0;
        return I_RAIL;
    }
    int drops=0;
    for(int side=-1;side<=1;side+=2){
        IHit seat,legs,lip;
        float x=side*.16f;
        if(!idleRay(p,offsetIdle(a,f,-.16f,x,.22f),offsetIdle(a,f,-.16f,x,-.14f),&seat)||
           !seat.hit||seat.normal.z<.93f||fabsf(seat.pos.z-a.z)>.07f||!idleFixed(seat.entity))return 0;
        if(!idleRay(p,offsetIdle(a,f,0,x,.34f),offsetIdle(a,f,.62f,x,.34f),&lip)||lip.hit)return 0;
        if(!idleRay(p,offsetIdle(a,f,.36f,x,.36f),offsetIdle(a,f,.36f,x,-.44f),&legs))return 0;
        if(!legs.hit)drops++;
        else if(!idleFixed(legs.entity)||legs.normal.z<.9f||fabsf(legs.pos.z-a.z)>.10f)return 0;
    }
    if(drops==2&&ledgeMode)return I_LEDGE;
    return drops==0&&standingMode?I_WAIT:0;
}
static bool idleMatching(Pair p){
    Pair yes={0};
    return idleOwn&&sameRide(p,idlePed)&&cycleRead(iid[IUsing],p,3,idleOwn,&yes)&&yes.lo;
}
static uint32_t idleBase;
static float idleHeading;
static uint64_t idleAgain,exitAt,settledAt;
static unsigned queued;
static IVec anchor;
static bool normalExit(Pair p){
    Pair v;
    if(iid[INormal])cycleRead(iid[INormal],p,2,0,&v);
    return cycleRead(iid[IExit],p,4,0,&v);
}
static bool readyToRest(Pair p){
    return idleStill(p)&&idleFlag(IFoot,p,true)&&idleFlag(IFall,p,false)&&
           idleFlag(IRag,p,false)&&idleFlag(IDead,p,false)&&idleFlag(ISwim,p,false);
}
static void idlePlay(Pair p,uint32_t pose,uint64_t now){
    vise_native_ctx_v1 c={.arg_count=8,.args={p.lo,p.hi,pose,UINT32_MAX,1,0,0,0}};
    memcpy(&c.args[6],&idleHeading,4);
    if(!idleInvoke(IStart,&c)){note("GK1000: idle request failed");return;}
    missedIdle=0;idleStarted=now;idleCheck=now+200;idleOwn=pose;confirmedIdle=false;
    char msg[75];snprintf(msg,sizeof msg,"GK1000: idle requested %08x",pose);note(msg);
}
static bool idleInterrupt(void);
static void idleRelease(void){
    queued=0;
    if(idleOwn&&!exitAt){
        // Never clear a different task or another character's scenario.
        Pair p,v;
        if(cycleRead(ped,(Pair){0},0,0,&p)&&sameRide(p,idlePed)&&
           cycleRead(vehicle,p,5,0,&v)&&!v.lo&&idleMatching(p))
            normalExit(p);
    }
    exitAt=settledAt=queued=idleAgain=0;idleOwn=0;idleSince=0;confirmedIdle=false;
}
static bool idleHeld(void){return idleMode&&(key(idleMode==1?17:'I')||(idleOwn&&key(17)));}
static bool idleInterrupt(void){
    return key(forwardKey)||key(backKey)||key(leftMove)||key(rightKey)||
           key(1)||key(2)||key(16)||key(18)||key(32)||key('F')||key('Q')||key('P')||
           key(9)||key(27)||key(bypassKey);
}
static void idleTick(Pair p,uint64_t now){
    idleTicked=true;
    if(idleOwn){
        if(!idleHeld()){
            idleSpent=false;
            if(idleAgain){
                bool exitNow=now-idleAgain>=600;idleAgain=0;
                if(exitNow){idleRelease();return;}
                queued++;
            }
        }else if(!idleSpent){
            if(!idleAgain)idleAgain=now;
            if(now-idleAgain>=600){idleRelease();idleSpent=true;return;}
        }
        if(!sameRide(p,idlePed)){idleRelease();return;}
        if(!exitAt&&!queued&&now<idleCheck)return;
        idleCheck=now+180;
        if((idleCar.lo||idleCar.hi)&&!idleStill(idleCar)){idleRelease();return;}
        if(exitAt){
            // Let the existing exit animation run. Never clear a replacement task.
            if(now-exitAt>4000){note("GK1000: idle exit timeout");idleRelease();return;}
            if(!idleFlag(IAny,p,false)){
                if(idleFlag(IAny,p,true)&&!idleMatching(p)){idleRelease();return;}
                settledAt=0;return;
            }
            if(!readyToRest(p)){settledAt=0;return;}
            if(!settledAt){settledAt=now;return;}
            if(now-settledAt<160)return;
            IVec a;
            if(!idleVec(ICoord,p,&a)||hypotf(a.x-anchor.x,a.y-anchor.y)>.38f||fabsf(a.z-anchor.z)>.35f){
                note("GK1000: idle anchor moved");idleRelease();return;
            }
            uint32_t resume=idleVariant(idleBase,now,false);
            anchor=a;
            exitAt=settledAt=idleOwn=0;
            idlePlay(p,resume,now);
            if(!idleOwn)idleRelease();
            return;
        }
        if(idleMatching(p)){
            if(!confirmedIdle)note("GK1000: idle confirmed");
            confirmedIdle=true;missedIdle=0;
            if(queued&&now-idleStarted>=650){
                queued--;
                if(normalExit(p)){exitAt=now;note("GK1000: idle changing pose");}
                else note("GK1000: idle exit failed");
            }
        }else{
            if(!((confirmedIdle&&++missedIdle>=3)||(!confirmedIdle&&now-idleStarted>2600)))return;
            // Never restart an interrupted scenario or clear a replacement task.
            note(confirmedIdle?"GK1000: idle ended by game":"GK1000: idle unconfirmed");
            exitAt=settledAt=queued=idleAgain=0;idleOwn=0;idleSince=0;confirmedIdle=false;
        }
        return;
    }
    if(idleSpent)return;
    if(!idleSince){idleSince=now;idlePed=p;return;}
    if(!sameRide(p,idlePed)){idleSpent=true;return;}
    if(now-idleSince<600)return;
    idleSpent=true;
    if(!idleReady){
        idleReady=true;
        for(int j=0;j<INum;j++)resolve(idleNames[j],&iid[j]);
    }
    if(!iid[IUsing]||!iid[IExit]||!idleStill(p)||!idleFlag(IFoot,p,true)||
       !idleFlag(IFall,p,false)||!idleFlag(IRag,p,false)||!idleFlag(IDead,p,false)||
       !idleFlag(ISwim,p,false)||!idleFlag(IAny,p,false)){
        note("GK1000: idle skipped (busy, moving or unavailable)");return;
    }
    idleCar=(Pair){0};
    uint32_t pose=idlePick(p,&idleCar);float heading;
    if(!pose||!idleFloat(IHeading,p,&heading)||!idleVec(ICoord,p,&anchor)){note("GK1000: idle no suitable surface");return;}
    idleBase=pose;idleHeading=heading;
    idleStretch=idleFlag(IMale,p,false);
    idlePlay(p,idleVariant(pose,now,true),now);
}

