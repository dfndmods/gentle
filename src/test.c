#ifndef TEST_SIZE
#define TEST_SIZE 185020416
#endif
#define TEST
#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
static bool missingPause,missingCar;
static bool keys[256],focus=true,car=true,menuOpen,paused,reject,err;
static float gas,brake,x,y;
static uint64_t ms;
static bool key(int k){return keys[k];}
static bool focused(void){return focus;}
static uint64_t GetTickCount64(void){return ms;}
#include <stddef.h>
static bool snapshot(uint64_t,void*,size_t);
#include "plugin.c"
static bool quick,shopping,modal,unreadable,front;
static bool snapshot(uint64_t addr,void *dest,size_t bytes){
 uint64_t v=0;
 if(addr==imageBase+0x09848c01)v=front;
 else if(addr==imageBase+0x0abbe2e0)v=0;
 else if(addr==imageBase+0x0999abd8)v=0x20000;
 else if(addr==imageBase+0x09e24df8)v=0x30000;
 else if(addr==0x30014)v=modal;
 else if(addr==0x20020){Table t={0x40000,3};memcpy(dest,&t,bytes);return true;}
 else if(addr==0x40000){Entry list[]={{0x01c46ad2,0,0x50000},{0x2c790e9c,0,0x58000},{0x4ce02008,0,0x60000}};
 if(unreadable)return false;
 memcpy(dest,list,bytes);return true;}
 else if(addr==0x58000||addr==0x50000||addr==0x60000){
   v=0x70000;memset(dest,0,bytes);memcpy(dest,&v,8);
   unsigned char *b=dest;b[58]=2;b[52]=((addr==0x60000&&shopping)||(addr==0x58000&&quick))?2:1;return true;}
 else if(addr==0x70028)v=imageBase+0x04df8430;
 else return false;
 assert(bytes<=8);memcpy(dest,&v,bytes);return true;
}
static void say(void *u,vise_log_level_t l,vise_str_view_t s){puts(s.data);}
static vise_status_t image(void *u,vise_target_image_info_v1 *i){i->image_size=TEST_SIZE;i->coff_timestamp=0x6AF783D4;i->base_address=0x140000000ULL;i->build=view("1.0.2.1");return VISE_OK;}
static vise_status_t menu(void *u,int32_t *m){*m=menuOpen;return VISE_OK;}
static bool gymContext,combat,gymScript,table,duck,sea,air,golfTable;
static uint64_t model=42;
static bool underwater,brakeSet;
static int writes,passenger,lights,driverReads;
static int runningEngine=1;
static vise_status_t lookup(void *u,vise_str_view_t n,uint64_t *id){*id=!strcmp(n.data,"PAD::GET_CONTROL_NORMAL")?26:!strcmp(n.data,"PAD::SET_CONTROL_VALUE_NEXT_FRAME")?27:!strcmp(n.data,"ENTITY::GET_ENTITY_SPEED_VECTOR")?25:!strcmp(n.data,"VEHICLE::IS_THIS_MODEL_A_PLANE")?23:!strcmp(n.data,"VEHICLE::IS_THIS_MODEL_A_HELI")?24:!strcmp(n.data,"PED::IS_PED_IN_ANY_BOAT")?22:!strcmp(n.data,"HUD::_UICONTROLLER_GET_MINIGAME_INSTANCE")?21:!strcmp(n.data,"PED::IS_PED_USING_SCENARIO_HASH")?20:!strcmp(n.data,"VEHICLE::GET_DRIVER_OF_VEHICLE")?18:!strcmp(n.data,"VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS")?19:!strcmp(n.data,"PED::IS_PED_SWIMMING_UNDER_WATER")?17:!strcmp(n.data,"VEHICLE::_IS_VEHICLE_HANDBRAKE_ON")?16:!strcmp(n.data,"PED::GET_VEHICLE_PED_IS_USING")?12:!strcmp(n.data,"ENTITY::GET_ENTITY_MODEL")?13:!strcmp(n.data,"VEHICLE::IS_THIS_MODEL_A_BICYCLE")?14:!strcmp(n.data,"VEHICLE::SET_VEHICLE_HANDBRAKE")?15:!strcmp(n.data,"PED::IS_PED_CROUCHING")?8:!strcmp(n.data,"PED::GET_PED_STEALTH_MOVEMENT")?9:!strcmp(n.data,"PED::IS_PED_IN_ANY_PLANE")?10:!strcmp(n.data,"PED::IS_PED_IN_ANY_HELI")?11:!strcmp(n.data,"PAD::IS_CONTROL_ENABLED")?6:!strncmp(n.data,"SCRIPT::",8)?7:!strcmp(n.data,"PED::GET_VEHICLE_PED_IS_IN")?4:!strcmp(n.data,"VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING")?5:n.data[0]=='H'?1:n.data[1]=='E'?2:3;return ((*id==1&&missingPause)||(*id==2&&missingCar))?VISE_ERR_NOT_FOUND:VISE_OK;}
static int padWrites,padReject;static float padAxis[2],padValue;static unsigned padAction;
static float boatSpeed;static bool simulateMove;static int moves; static bool male; static IVec destination;
static int scene,exits,startsIdle;
static unsigned playing;
static bool useGrinder,minigameInstance;
static IVec rayA,rayB;
static vise_status_t invoke(void *u,uint64_t id,vise_native_ctx_v1 *c){
 if(id>=100&&id<100+INum){
    switch(id-100){
    case ICoord:case IFwd:{
        IVec pos=id==100+ICoord?(IVec){0,0,1}:c->args[0]==55&&scene!=5?(IVec){1,0,0}:(IVec){0,1,0};
        if(simulateMove&&id==100+ICoord&&moves)pos=destination;
        memcpy(c->returns,&pos,16);break;}
    case IProbe:
        assert(c->arg_count==8);memcpy(&rayA,c->args,16);memcpy(&rayB,c->args+2,16);c->returns[0]=41;break;
    case IResult:{
        assert(c->arg_count==6&&c->args[0]==41&&!(c->args[2]%16)&&!(c->args[3]%16));
        IVec pos=rayB,n={0,0,1};Pair ent={0};bool hit=false;
        if(rayB.z<rayA.z){hit=rayB.y<.25f||scene==0||(scene==6&&rayA.x>0);pos.z=0;}
        if(rayB.y<-.5f&&scene>=2&&scene<=5){
            hit=true;n=(IVec){0,1,0};if(scene!=2)ent.lo=55;
        }
        if(scene==7&&rayB.y>.5f)hit=true;
        if((scene==9||scene==10)&&rayB.y>.5f&&rayB.z>.9f&&rayB.z<1.1f){
            hit=true;n=(IVec){0,-1,0};if(scene==10)ent.lo=55;
        }
        *(int*)(uintptr_t)c->args[1]=hit;
        memcpy((void*)(uintptr_t)c->args[2],&pos,16);memcpy((void*)(uintptr_t)c->args[3],&n,16);
        memcpy((void*)(uintptr_t)c->args[4],&ent,16);c->returns[0]=scene==8?1:2;break;}
    case ISpeed: if(c->args[0]==55&&scene==4)c->returns[0]=0x40000000;break;
    case IFoot:case IModel:case ICarModel:c->returns[0]=1;break;
    case ICar:c->returns[0]=c->args[0]==55;break;
    case IAny:c->returns[0]=playing!=0;break;
    case IUsing:assert(c->arg_count==3);c->returns[0]=playing==c->args[2];break;
    case IStart:assert(c->arg_count==8&&c->args[3]==UINT32_MAX);playing=c->args[2];startsIdle++;break;
    case IMale:c->returns[0]=male;break;
    case INormal:assert(c->arg_count==2);break;
    case IExit:assert(c->arg_count==4);playing=0;exits++;break;
    }
    return VISE_OK;
 }
 if(id==26){
    assert(c->arg_count==2&&c->args[0]==0);
    float v=c->args[1]==0x8A81C00Cu?padAxis[0]:c->args[1]==0xFDA83190u?padAxis[1]:0;
    memcpy(c->returns,&v,4);return VISE_OK;
 }
 if(id==27){
    assert(c->arg_count==3&&c->args[0]==0);
    padAction=c->args[1];memcpy(&padValue,c->args+2,4);padWrites++;
    c->returns[0]=!padReject;return VISE_OK;
 }
 if(id==25){assert(c->arg_count==3&&c->args[2]==1);memcpy((char*)c->returns+4,&boatSpeed,4);return VISE_OK;}
 if(id==23||id==24){assert(c->arg_count==1);c->returns[0]=c->args[0]==(id==23?888:889);return VISE_OK;}
 if(id==22){c->returns[0]=sea;return VISE_OK;}
 if(id==20){assert(c->arg_count==3);c->returns[0]=useGrinder&&c->args[2]==0x0A7E6674u;return VISE_OK;}
 if(id==21){assert(c->arg_count==0);c->returns[0]=minigameInstance;return VISE_OK;}
 if(id==18){driverReads++;assert(c->arg_count==2);c->returns[0]=passenger?55:89;c->returns[1]=54;return VISE_OK;}
 if(id==19){assert(c->arg_count==4&&c->args[0]==model+4&&c->args[1]==100);writes++;
 int bit=1<<c->args[2];if(c->args[3])lights|=bit;else lights&=~bit;return VISE_OK;}
 if(id==1)c->returns[0]=paused;
 else if(id==2){assert(c->arg_count==5&&c->args[0]==89&&c->args[1]==54);c->returns[0]=car;}
 else if(id==3){c->returns[0]=89;c->returns[1]=54;}
 else if(id==4){assert(c->arg_count==3&&c->args[0]==89&&c->args[1]==54&&!c->args[2]);c->returns[0]=99;c->returns[1]=100;}
 else if(id==5){assert(c->arg_count==2&&c->args[0]==99&&c->args[1]==100);c->returns[0]=runningEngine;}
 else if(id==6){assert(c->arg_count==2);c->returns[0]=c->args[1]==0x07CE1E61?combat:gymContext;}
 else if(id==7){assert(c->arg_count==1);c->returns[0]=c->args[0]==0x047430EA?gymScript:c->args[0]==0xda956bab?table:c->args[0]==0x31e7ec5f?golfTable:0;}
 else if(id==17){assert(c->arg_count==2);c->returns[0]=underwater;}
 else if(id==16){assert(c->arg_count==2);c->returns[0]=brakeSet;}
 else if(id==12){assert(c->arg_count==2);c->returns[0]=model+4+(air?100:sea?200:0);c->returns[1]=100;}
 else if(id==13){assert(c->arg_count==2);c->returns[0]=model;}
 else if(id==14){assert(c->arg_count==1);c->returns[0]=model==999;}
 else if(id==15){assert(c->arg_count==3);brakeSet=c->args[2]!=0;}
 else if(id>=8&&id<=11){assert(c->arg_count==2);c->returns[0]=id==8?duck:id==10?air:0;}
 else assert(0);
 return err?VISE_ERR_UNAVAILABLE:VISE_OK;
}
static int calls,removed;
static bool support=true,rejectCar,rejectLook;
static float rx,ry;
static unsigned sent;
static void btn(void*p,uint32_t n,uint32_t v){assert(p==&ms&&n<16);sent=v;}
static unsigned button(unsigned n,unsigned v){cycleButton(&ms,n,v);return sent;}
static void rightStick(void *p,float a,float b){assert(p==&ms);rx=a;ry=b;}
static float look(void){rightInput(&ms,0,0);return rx;}
static void stick(void*p,float a,float b){assert(p==&ms);x=a;y=b;calls++;}
static void trig(void*p,uint32_t n,float v,float r,float e){
 assert(p==&ms&&r==.1f&&e==.9f);if(n)gas=v;else brake=v;calls++;
}
static vise_status_t cap(void*u,vise_str_view_t name,int32_t*out){assert(!strcmp(name.data,"hooks"));*out=support;return VISE_OK;}
static vise_status_t attach(void*u,const vise_hook_desc_v1*d,vise_handle_t*out){
 assert(d->size==sizeof(*d));
 if(d->target_rva==0x1fec90){if(reject)return VISE_ERR_NOT_SUPPORTED;*d->original=stick;out->id=1;}
 else if(d->target_rva==0x439eeb0){*d->original=btn;out->id=4;}
 else if(d->target_rva==0x20cd2b0){if(rejectLook)return VISE_ERR_NOT_SUPPORTED;*d->original=rightStick;out->id=3;}
 else{assert(d->target_rva==0x439eef0);if(rejectCar)return VISE_ERR_NOT_SUPPORTED;*d->original=trig;out->id=2;}
 return VISE_OK;
}
static vise_status_t detach(void*u,vise_handle_t id){assert(id.id==1||id.id==3);removed++;return VISE_OK;}
#define EQ(a,b) assert(fabsf((a)-(b))<.0001f)
static void run(const char*held){
 memset(keys,0,sizeof keys);while(*held)keys[(unsigned char)*held++]=true;
 ms+=40;tick(NULL,.04);
}
static void axes(float a,float b,float g,float br){
 int old=calls;
 leftInput(&ms,a,b);triggerInput(&ms,1,g,.1f,.9f);triggerInput(&ms,0,br,.1f,.9f);
 assert(calls==old+3);
}
int main(void){
 (void)sub;(void)scale;
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=lookup,.invoke_native=invoke,
 .query_capability=cap,.register_hook=attach,.unregister_hook=detach};
 h=&host;missingPause=true;
 assert(startOn&&masterOn&&sharedZ&&idleProps);
 // Retain regression coverage for separate controls and legacy tap-to-exit.
 wheelOnly=false;pressureStep=4;sharedZ=0;settings=(Settings){40,50,65,false};syncBrake(&settings);
 initialPositions(100,100);
 assert(settings.walk==100&&settings.gas==100&&settings.brake==100);
 assert(defaults.walk==40&&defaults.gas==50&&defaults.brake==68);
 setValue(WALKDEF,35,true);setValue(GASDEF,55,true);
 assert(defaults.walk==35&&defaults.gas==55&&settings.walk==100&&settings.gas==100);
 setValue(WALKDEF,40,true);setValue(GASDEF,50,true);
 settings=defaults;initialPositions(settings.walk,settings.gas);
 assert(settings.walk==40&&settings.gas==50&&settings.brake==68);
 vise_target_image_info_v1 img={0};image(NULL,&img);
 img.image_size--;assert(!startPad(&img));img.image_size++;
 img.coff_timestamp++;assert(!startPad(&img));img.coff_timestamp--;
 support=false;assert(!startPad(&img));support=true;
 reject=true;assert(!startPad(&img));reject=false;
 rejectCar=true;assert(!startPad(&img)&&removed==1);rejectCar=false;
 kayakEnabled=cycleEnabled=0;car=false;run("");run("W");assert(!installed&&request==0);
 kayakEnabled=cycleEnabled=1;run("Z");assert(installed&&!active&&pending);
 ms+=210;run("Z");assert(meter&&!active);axes(0,0,1,.75f);EQ(gas,0);EQ(brake,.75f);
 motion=-225;run("Z");axes(0,0,0,.25f);EQ(gas,.5f);EQ(brake,.25f);
 run("Z");axes(0,0,0,0);EQ(gas,.5f);
 motion=-800;run("Z");axes(0,0,0,0);EQ(gas,1);
 motion=90;run("ZW");axes(0,0,1,0);EQ(gas,.8f);
 motion=600;run("Z");axes(0,0,1,0);EQ(gas,0);
 run("");assert(!active&&!meter&&!request);
 run("X");run("");assert(!active&&!meter);
 run("X");ms+=300;run("X");assert(meter&&leftMeter);
 motion=-225;run("X");axes(0,0,.75f,0);EQ(gas,.75f);EQ(brake,.5f);
 motion=-300;run("XZ");axes(0,0,0,0);EQ(gas,0);EQ(brake,1);
 motion=360;run("X");axes(0,0,.6f,1);EQ(gas,.6f);EQ(brake,.2f);
 run("");assert(!active&&!meter&&!request);
 leftKey='K';run("K");ms+=300;run("K");motion=-135;run("K");axes(0,0,0,0);EQ(brake,.3f);
 menuOpen=true;run("K");assert(!request&&!meter);menuOpen=false;run("");run("");leftKey='X';
 shopping=true;run("Z");ms+=300;run("Z");assert(!meter);shopping=false;run("");run("");
 modal=true;run("Z");ms+=300;run("Z");assert(meter);run("");modal=false;run("");run("");
 run("Z");ms+=300;run("Z");focus=false;run("Z");assert(!meter&&!request);focus=true;run("");
 run("Z");run("");assert(active);
 run("Z");ms+=300;run("Z");assert(meter&&active);motion=-180;run("Z");axes(0,0,0,0);EQ(gas,.4f);
 ms+=151;axes(0,0,0,0);EQ(gas,0);
 run("");assert(active&&!meter&&settings.walk==40&&settings.gas==50);
 run("W");axes(0,-1,1,1);EQ(y,-walkPressure(40));EQ(gas,1);EQ(brake,1);
 run("WA");axes(-1,-1,1,1);EQ(x,-(walkPressure(40)*.70710678f));EQ(y,x);
 run("DS");axes(.7071f,.7071f,0,0);EQ(x,(walkPressure(40)*.70710678f));EQ(y,x);
 run("A");axes(-.1f,0,0,0);EQ(x,-.4f);
 run("W\020");axes(0,-1,0,0);EQ(y,-1);
 run("W");axes(0,1,0,0);EQ(y,1);
 run("W");ms+=151;axes(0,-1,0,0);EQ(y,-1);
 run("W");axes(0,-1,0,0);EQ(y,-walkPressure(40));
 run("ZW");run("W");axes(0,-1,0,0);EQ(y,-1);
 run("W");run("Z");run("W");car=true;run("W");assert(!active&&!request);
 run("Z");run("WA");axes(-1,0,1,0);EQ(gas,.5f);EQ(x,-1);
 run("S");axes(0,0,0,1);EQ(brake,.68f);
 run("WS");axes(0,0,1,1);EQ(gas,1);EQ(brake,1);
 run("");axes(-1,0,1,1);EQ(x,-1);EQ(gas,1);EQ(brake,1);
 run("\273");run("");run("W");axes(0,0,1,0);EQ(gas,.55f);
 run("S");axes(0,0,0,1);EQ(brake,.72f);
 for(int j=0;j<30;j++)run("\275\273");
 run("");assert(settings.gas==50&&settings.brake==68);
 run("W\t");axes(0,0,1,0);EQ(gas,1);
 shopping=true;run("W");assert(!request);shopping=false;run("");run("");run("W");axes(0,0,1,0);EQ(gas,.5f);
 menuOpen=true;run("W");assert(!request);menuOpen=false;run("");run("");run("W");assert(request);
 run("W\011");assert(active&&!request);
 focus=false;run("W");assert(!request&&active&&driveWanted);
 wheelRaw=120;focus=true;run("WZ");run("W");axes(0,0,1,0);EQ(gas,.5f);assert(active&&driveWanted);
 // Explicit modal toggle: no key held and no W/S. Test both directions.
 modal=true;run("Z");run("");assert(meter&&locked&&!leftMeter);
 wheelRaw=120;wheelMsg=120;run("");axes(0,0,0,1);EQ(gas,.04f);EQ(brake,1);
 wheelRaw=60;run("");assert(percent==4);wheelRaw=60;run("");assert(percent==8);
 run("X");run("");assert(leftMeter&&meter&&percent==0);
 wheelRaw=1440;run("");axes(0,0,.75f,0);EQ(brake,.48f);EQ(gas,.75f);
 run("Z");run("");assert(!leftMeter&&meter&&percent==0);
 run("Z");run("");assert(!meter&&!request);
 run("X");run("");modal=false;run("");assert(!meter&&!request);run("");
 car=false;run("");assert(active&&walkWanted);
 run("W\020");axes(0,-1,0,0);EQ(y,-1);
 wheelRaw=-120;run("W\020");axes(0,-1,0,0);EQ(y,-sprintPressure(96));
 assert(settings.walk==40&&feedback==SPRINT);
 run("W");axes(0,-1,0,0);EQ(y,-walkPressure(40));
 run("W\020");axes(0,-1,0,0);EQ(y,-sprintPressure(96));
 run("W\020\004");assert(sprintPct==100&&settings.walk==40);run("");
 wheelRaw=1800;run("W");assert(settings.walk==100&&!button(6,0));
 wheelRaw=2400;run("W");assert(settings.walk==100&&!button(6,0));
 ms+=360; run("WA");axes(-1,-1,0,0);assert(!button(6,0));EQ(y,-.70710678f);
 run("D");axes(1,0,0,0);EQ(x,1);assert(!button(6,0));
 run("W");axes(0,-1,0,0);EQ(y,-1);
 wheelRaw=-3000;run("W\020");assert(sprintPct==1&&settings.walk==100);
 axes(0,-1,0,0);EQ(y,-.8f);
 float prior=.8f;
 for(int t=40;t<=880;t+=40){
    run("W\020");axes(.01f,-1,0,0);assert(-y<=prior+.0001f&&-y>=.2099f);
    if(t<=300)EQ(y,-.80f);
    prior=-y;
 }
 EQ(y,-.21f);
 run("");run("W\020");axes(0,-1,0,0);EQ(y,-.21f);
 for(int j=1;j<=100;j++){
    sprintPct=j;run("WD\020");assert(button(6,4)==4);
    axes(.70710678f,-.70710678f,1,1);EQ(x,sprintPressure(j)*.70710678f);EQ(y,-x);
    axes(0,0,0,0);EQ(y,-sprintPressure(j)*.70710678f);
    run("W\020");axes(.011f,-1,0,0);EQ(x,0);EQ(y,-sprintPressure(j));
    if(j>1)assert(sprintPressure(j)>sprintPressure(j-1));
 }
 sprintPct=75;run("W\020");axes(0,-1,0,0);EQ(y,-.80f);
 for(int j=0;j<8;j++){run("W");axes(0,-1,0,0);EQ(y,-.8f);}
 assert(!button(6,0));
 for(int j=0;j<5;j++){run("W");axes(0,-1,0,0);EQ(y,-.8f);assert(!button(6,0));}
 run("W");axes(0,-1,0,0);assert(y<-.80f&&y>-.99f);
 ms+=110;run("W");axes(0,-1,0,0);EQ(y,-1);
 EQ(walkPressure(1),.21f);EQ(walkPressure(100),1);EQ(walkPressure(40),.40f);
 EQ(sprintPressure(1),.21f);EQ(sprintPressure(75),.80f);EQ(sprintPressure(76),.81f);EQ(sprintPressure(100),1);
 sprintPct=100;wheelRaw=-6000;run("W");axes(0,-1,0,0);EQ(y,-.21f);
 for(int w=1;w<=100;w++){
    settings.walk=w;run("W");
    axes(.011f,-1,0,0);EQ(x,0);EQ(y,-walkPressure(w));
    axes(-.008f,0,0,0);EQ(x,0);EQ(y,-walkPressure(w));
 }
 settings.walk=1;run("A");axes(-1,0,0,0);EQ(x,-.21f);
 run("WA");axes(-1,-1,0,0);EQ(sqrtf(x*x+y*y),.21f);assert(!button(6,0));
 run("\275");run("");assert(settings.walk==1);
 run("\004");run("");assert(settings.walk==40);
 wheelRaw=120;run("W");assert(settings.walk==44);
 run("W\004");assert(settings.walk==40&&active&&settings.gas==50);
 wheelRaw=120;run("W\004");assert(settings.walk==44);
 wheelRaw=-120;run("W");assert(settings.walk==40);
 run("\277");run("");assert(!steering);
 car=true;run("W");axes(0,0,1,0);EQ(gas,.5f);assert(active&&driveWanted);
 run("Z");run("");assert(!active&&!driveWanted&&walkWanted);
 run("\277");run("");assert(steering&&!active);
 run("D");axes(1,.4f,1,0);EQ(x,.6f);EQ(y,.4f);EQ(gas,1);
 run("A");axes(-1,0,0,0);EQ(x,-.6f);
 run("");axes(0,0,0,0);EQ(x,-.6f);
 run("\274");run("");assert(limit==55);
 run("\276");run("");assert(limit==60);
 run("\274");run("");for(int j=0;j<27;j++)run("\274\276");run("");assert(limit==60);
 for(int j=0;j<20;j++){run("\274");run("");}
 assert(limit==25);
 run("A");axes(-1,0,0,0);EQ(x,-.25f);
 keys['A']=false;keys['D']=true;axes(1,0,0,0);EQ(x,.25f);
 axes(.12f,0,0,0);EQ(x,.12f);
 keys['D']=false;axes(0,0,0,0);EQ(x,.12f);ms+=100;axes(0,0,0,0);EQ(x,0);
 run("\276");run("");assert(limit==30);
 // Test both directions at every whole percent, including the last ms before full lock.
 for(int pct=25;pct<=100;pct++)for(int direction=-1;direction<=1;direction+=2){
   limit=pct;run("");
   int end=170;
   const char *held=direction<0?"A":"D";
   run(held);
   for(int t=0;t<=end;t++){
      if(t){ms++;if(t%30==0)tick(NULL,.03);}
      axes(direction,0,0,0);
      float expected=pct*.01f;
      if(t>70)expected+=(1-expected)*(t-70)/(end-70);
      EQ(x,expected*direction);
   }
   run("");axes(0,0,0,0);EQ(x,direction);
   ms+=50;axes(0,0,0,0);EQ(x,direction*.5f);
   ms+=50;axes(0,0,0,0);EQ(x,0);
 }
 limit=50;run("D");axes(1,0,0,0);EQ(x,.5f);
 ms+=70;axes(1,0,0,0);EQ(x,.5f);
 ms+=10;run("D");axes(1,0,0,0);EQ(x,.75f);
 ms+=10;run("D");axes(1,0,0,0);EQ(x,1);
 keys['D']=false;keys['A']=true;axes(-1,0,0,0);EQ(x,-.5f);
 run("");axes(0,0,0,0);EQ(x,-.5f);
 limit=25;run("A");axes(-1,0,0,0);EQ(x,-.25f);
 for(int j=0;j<5;j++)run("A");
 axes(-1,0,0,0);EQ(x,-1);
 ms+=100;
 axes(-1,0,0,0);EQ(x,-1);
 run("");run("A");axes(-1,0,0,0);EQ(x,-.25f);
 run("");limit=30;
 run("Z");run("");assert(active&&steering);wheelRaw=240;run("WD");axes(1,0,1,0);EQ(gas,.58f);
 run("WD\020");axes(1,0,1,0);EQ(gas,1);assert(bypassed&&steering&&active&&settings.gas==58);
 run("WD");axes(1,0,1,0);EQ(gas,.58f);assert(!bypassed&&feedback==GAS);
 quick=true;run("Q");wheelRaw=240;run("Q");
 rightInput(&ms,.25f,.14f);EQ(rx,.25f);EQ(ry,-1);assert(!button(12,0)&&!button(14,0)&&settings.gas==58);
 run("Q");run("Q");rightInput(&ms,0,.14f);EQ(ry,.14f);run("Q");rightInput(&ms,0,0);EQ(ry,-1);
 run("");assert(!navPulse);
 wheelRaw=-120;run("%");rightInput(&ms,0,0);EQ(ry,1);assert(!button(14,0)&&settings.gas==58);
 quick=false;run("%");rightInput(&ms,0,.3f);EQ(ry,.3f);run("");
 run("%");ms+=430;wheelRaw=120;run("%");rightInput(&ms,.1f,0);EQ(ry,-1);assert(settings.gas==58);
 keys[37]=false;keys['Q']=true;rightInput(&ms,0,.26f);EQ(ry,.26f);run("");
 shopping=true;navMode=2;run("");wheelRaw=-120;run("");assert(button(14,0)==128);
 shopping=false;run("");run("");assert(!button(14,0)&&!navPulse);navMode=1;
 quick=true;modal=true;run("Q");wheelRaw=120;run("Q");rightInput(&ms,0,0);EQ(ry,-1);
 focus=false;rightInput(&ms,0,.2f);EQ(ry,.2f);run("");assert(!navPulse&&!navQueue);
 focus=true;quick=modal=false;run("");run("");run("");
 setValue(NAV_WHEEL,0,false);quick=true;run("Q");wheelRaw=120;run("Q");
 assert(!button(12,0)&&!navPulse&&settings.gas==62);
 quick=false;run("");wheelRaw=-120;run("");assert(settings.gas==58);
 setValue(NAV_WHEEL,1,false);
 // VK_LEFT, VK_UP and VK_DOWN are 37, 38 and 40.
 run("&");assert(!navPulse&&button(12,64)==64);
 quick=true;run("%&");assert(!navPulse);run("%");
 run("%&");rightInput(&ms,.2f,.15f);EQ(ry,-1);EQ(rx,.2f);
 for(int i=0;i<12;i++)run("%&");
 assert(!navPulse&&!navQueue);
 run("%");run("%(");rightInput(&ms,0,0);EQ(ry,1);
 run("");assert(!navPulse);quick=false;
 run("%");ms+=450;run("%&");rightInput(&ms,0,0);EQ(ry,-1);
 run("");run("%&(");assert(!navPulse);run("");
 shopping=true;navMode=2;run("%(");assert(!navPulse);shopping=false;
 navMode=1;run("");run("");run("");assert(settings.gas==58);
 int savedBrake=settings.brake;
 run("S");axes(0,0,0,1);EQ(brake,savedBrake*.01f);
 keys[160]=true;axes(0,0,0,1);EQ(brake,1);EQ(gas,0);
 run("S\241");axes(0,0,0,1);EQ(brake,1);assert(bypassed&&brakeLimit==100&&gasLimit==100);
 run("\020");axes(0,0,0,0);EQ(gas,0);EQ(brake,0);
 run("S\020");axes(0,0,0,1);EQ(brake,1);
 run("S");axes(0,0,0,1);EQ(brake,savedBrake*.01f);assert(settings.brake==savedBrake);
 run("W");keys[161]=true;axes(0,0,1,0);EQ(gas,1);
 keys[161]=false;axes(0,0,1,0);EQ(gas,.58f);
 bypassKey='V';run("S\020");axes(0,0,0,1);EQ(brake,savedBrake*.01f);
 run("SV");axes(0,0,0,1);EQ(brake,1);bypassKey=16;run("");
 shopping=true;run("Z");wheelRaw=120;run("\277");run("");assert(active&&steering&&!request&&!stickCommand);
 shopping=false;run("");run("");assert(settings.gas==58&&steering&&active);
 run("\004");assert(settings.gas==50&&settings.brake==68&&steering&&limit==30&&active);
 wheelRaw=120;run("\004");assert(settings.gas==54);
 run("");middleEvent=true;run("");assert(settings.gas==50);
 wheelRaw=-120;run("");assert(settings.gas==46);
 runningEngine=0;run("W");axes(0,0,1,0);EQ(gas,1);assert(settings.gas==46);
 runningEngine=1;run("W");axes(0,0,1,0);EQ(gas,.46f);
 run("");run("W");axes(0,0,1,0);EQ(gas,.46f);
 runningEngine=0;run("S");axes(0,0,0,1);EQ(gas,0);EQ(brake,settings.brake*.01f);
 run("W");axes(0,0,1,0);EQ(gas,1);runningEngine=1;run("");
 Pair player={89,54};Input throttle={.vehicle=true,.w=true,.driveMod=true};
 runningEngine=0;assert(startCap(player,70,throttle,ms)==70);
 engineId=0;leaveVehicle();assert(startCap(player,40,throttle,ms)==100);
 assert(startCap(player,40,throttle,ms+500)==40);
 starting=false;assert(startCap(player,40,throttle,ms+500)==40);
 engineId=5;leaveVehicle();runningEngine=0;
 assert(startCap(player,25,throttle,ms)==100);
 assert(startCap(player,25,throttle,ms+2000)==25);
 assert(startCap(player,25,throttle,ms+2100)==25);
 throttle.w=false;startCap(player,25,throttle,ms+2150);throttle.w=true;
 assert(startCap(player,25,throttle,ms+2200)==100);
 runningEngine=1;assert(startCap(player,25,throttle,ms+2250)==25);
 shopping=true;run("\004");assert(settings.gas==46);
 shopping=false;run("");run("");run("\004");run("");assert(settings.gas==50);
 // Walk preference is independent of both vehicle controls.
 car=false;run("A");assert(steeringWanted&&!steering&&active&&!stickCommand);run("Z");run("");assert(!walkWanted&&offText&&!strcmp(offText,"GENTLE WALK OFF"));
 run("\277");run("D");axes(1,0,0,0);EQ(x,1);assert(steeringWanted&&!steering);
 car=true;run("A");axes(-1,0,0,0);EQ(x,-.3f);assert(steering&&active&&driveWanted&&!walkWanted);
 car=false;run("");run("Z");run("W");assert(active&&!steering&&!stickCommand&&feedback==WALK);
 run("\273");run("");run("\273");run("");assert(settings.walk==50);
 car=true;run("D");axes(1,0,0,0);EQ(x,.3f);assert(steering&&active&&driveWanted&&walkWanted);
 focus=false;run("");assert(!stickCommand&&steeringWanted);
 focus=true;run("");assert(steering&&stickCommand&&active);
 wheelRaw=360;run("W");axes(0,0,1,0);EQ(gas,.62f);
 for(int n=0;n<3;n++){
   run("W\011");focus=false;run("");run("Z");assert(!request&&!stickCommand&&active);
   focus=true;run("W");axes(0,0,1,0);EQ(gas,.62f);assert(steering&&active);
   car=false;run("W");axes(0,-1,1,0);EQ(y,-walkPressure(50));EQ(gas,1);assert(!steering&&active);
   run("Z");focus=false;run("");assert(!request&&active&&walkWanted);
   focus=true;run("W");axes(0,-1,0,0);EQ(y,-walkPressure(50));assert(active&&walkWanted);
   car=true;run("W");axes(0,-1,1,0);EQ(y,-1);EQ(gas,.62f);assert(steering&&active);
 }
 run("Z");run("");assert(steering&&!active);
 run("\277");run("");assert(!steering&&!active&&!stickCommand);
 assert(offText&&!strcmp(offText,"GENTLE STEERING OFF"));
 car=false;run("W");axes(0,-1,0,0);EQ(y,-walkPressure(50));assert(active&&walkWanted);
 car=true;run("");run("Z");run("");assert(active&&feedback==GAS);
 run("Z");run("");assert(offText&&!strcmp(offText,"GENTLE DRIVE OFF"));
 ms+=1200;run("");assert(!offText);
 car=false;run("W");axes(0,-1,0,0);EQ(y,-walkPressure(50));
 run("Z");run("");assert(!active&&!walkWanted);
 car=false;run("");run("\277");run("");car=true;run("A");
 axes(-1,0,0,0);EQ(x,-1);assert(!steeringWanted&&!steering&&!stickCommand);
 focus=false;run("");focus=true;run("W");assert(!active&&!driveWanted&&!walkWanted);
 // Gentle Gym. No automated trigger output from combat, shops or vehicles.
 gymContext=true;gymScript=true;run("\001\002");assert(!gymLive);
 car=false;combat=true;run("\001\002");assert(!gymLive&&!request);
 combat=false;shopping=true;run("\001\002");assert(!gymLive);shopping=false;run("");run("");
 run("\001");assert(!gymLive);
 run("\001\002");axes(0,0,1,1);assert(gymLive&&gymOwned);EQ(gas,1);EQ(brake,1);
 char liveLabel[64];gymCaption(liveLabel,sizeof liveLabel);
 assert(!strcmp(liveLabel,"GENTLE GYM    50%")&&testGymFill==50);
 wheelRaw=120;run("\001\002");assert(testGymFill==55&&gymLevel==55);
 run("R");assert(!gymLive&&savedGymLevel==55&&!gymSaveAt);
 ms+=1300;run("");run("\001\002");assert(gymLive&&gymLevel==55&&testGymFill==55);
 wheelRaw=1200;run("\001\002");assert(gymLevel==100&&testGymFill==100);
 run("");assert(!gymOwned&&gymPressure==0);
 wheelRaw=-1200;run("\001\002");assert(gymLevel==50&&settings.walk==50);
 gymCaption(liveLabel,sizeof liveLabel);assert(!strcmp(liveLabel,"GENTLE GYM    50%"));
 run("\002");axes(0,0,0,1);EQ(gas,.97f);EQ(brake,.97f);
 ms+=120;run("");axes(0,0,0,0);EQ(gas,.5f);EQ(brake,.5f);assert(testGymFill==25);
 ms+=160;run("");assert(!gymOwned&&gymPressure==0);
 gymLevel=10;run("\001\002");run("");assert(gymPressure<100);ms+=1720;run("");assert(gymPressure==50);
 run("\001\002");assert(gymPressure==100);
 ms+=3560;run("");assert(!gymOwned&&gymPressure==0);
 run("\001\002");run("");combat=true;run("");assert(!gymLive&&!request);combat=false;
 gymScript=false;modal=true;run("\001\002");assert(gymOwned);
 wheelRaw=-2400;run("\001\002");assert(gymLevel==10);
 wheelRaw=6000;run("\001\002");assert(gymLevel==100);
 gymLevel=50;run("");ms+=120;run("");assert(gymPressure==50);
 wheelRaw=120;run("");assert(gymPressure<50&&gymPressure>25);
 gymLevel=50;menuOpen=true;run("");assert(!gymLive&&!request);
 menuOpen=false;modal=false;run("");run("");
 gymContext=false;gymScript=false;run("\001\002");assert(!gymLive);
 run("");gymScript=true;controlsId=0;run("\001\002");assert(gymLive&&gymOwned);
 controlsId=6;run("\001\002");assert(gymLive&&gymOwned);
 run("R");ms+=1300;run("");combat=true;run("Z");assert(gymLive&&gymManual&&!gymOwned);
 run("R");gymScript=false;combat=false;ms+=1300;run("");
 run("\001\002");run("\001\002Z");assert(gymManual&&gymOwned&&!walkWanted);
 run("R");ms+=1300;run("");
 ms+=1100;walkWanted=true;run("\001\002");assert(!gymLive);
 run("\001\002Z");assert(gymLive&&gymOwned&&!meter&&!pending&&gymManual);
 for(int j=0;j<100;j++)run("\001\002");
 assert(gymOwned&&gymPressure==100);
 run("Z\001\002");assert(!gymLive&&!gymManual&&!gymOwned&&walkWanted&&!pending);
 ms+=1500;run("\001\002");assert(!gymLive);
 run("");gymContext=true;run("\001\002");assert(gymLive);
 run("W");assert(!gymLive&&walkWanted&&walkLimit);gymContext=false;
 walkWanted=false;run("");ms+=1500;
 gymManual=true;manualUntil=ms+12000;run("");run("\001\002");run("");
 ms+=500;run("");ms+=6200;run("");assert(!gymLive&&!gymManual&&!request);
 gymManual=true;manualUntil=ms+12000;run("");run("\001\002");assert(gymLive);
 focus=false;run("");assert(!gymLive&&!request);focus=true;gymManual=false;run("");
 wheelOnly=true;run("Z");ms+=260;run("Z");motion=-225;wheelRaw=120;run("Z");
 assert(meter&&percent==4);run("");wheelOnly=false;
 car=true;run("");
 // Activity isolation and axis routing.
 car=false;run("");modal=true;
 for(int i=0;i<200;i++)run("");
 assert(!poolLive&&!gymLive&&!poolCapture);
 setValue(SPORT_ON,0,true);run("P");assert(!poolLive);
 run("");setValue(SPORT_ON,1,true);run("\002P");assert(poolLive&&poolCapture);
 ms+=181000;run("");assert(!poolLive&&!poolCapture&&!poolStick);
 modal=false;run("");run("P");assert(poolLive);
 run("");run("\020P");assert(placing&&!poolCapture);
 const char *directions[]={"W","S","A","D","WA","WD","SA","SD","WS","AD","WASD",""};
 int xdir[]={0,0,-1,1,-1,1,-1,1,0,0,0,0};
 int ydir[]={-1,1,0,0,-1,-1,1,1,0,0,0,0};
 for(int j=0;j<12;j++){
    run(directions[j]);axes(.92f,-.68f,0,0);
    float mag=xdir[j]&&ydir[j]?.70710678f:1;
    if(j<4){
        float ax=x,ay=y;assert(ax*ay!=0);EQ(hypotf(ax,ay),1);
        axes(0,0,0,0);EQ(x,ax);EQ(y,ay);
        run(directions[j]);axes(0,0,0,0);assert(x*y!=0);
        EQ(x+ax,2*xdir[j]*.70710678f);EQ(y+ay,2*ydir[j]*.70710678f);
    }else if(j==11){EQ(x,.92f);EQ(y,-.68f);}else{EQ(x,xdir[j]*mag);EQ(y,ydir[j]*mag);}
 }
 keys['D']=true;axes(0,0,0,0);assert(x>.70f&&y!=0);keys['D']=false;ms+=240;run("");assert(poolAim==100);poolAim=35;run("\002\020P");run("\002");assert(!placing&&poolCapture);
 poolDX=20;poolDY=-20;run("\002");assert(look()>0&&ry<0);
 run("\002");EQ(look(),0);EQ(ry,0);
 poolDX=1;run("\002");float fine=look();float gain=18.9f*.35f/40.f;EQ(fine,.15f+.85f*1.031f*gain/hypotf(1,gain));
 poolDX=1;run("\002\020");EQ(look(),fine);
 poolDX=12;run("\002");float medium=look();assert(medium>fine);
 poolDX=80;run("\002");assert(look()>medium&&rx==1);
 poolDX=-1;run("\002");EQ(look(),-fine);
 poolDX=12;wheelRaw=120;run("\002");assert(poolAim==39&&look()>medium);
 wheelRaw=-120;run("\002");assert(poolAim==35);
 run("\002J");rightInput(&ms,-1,0);EQ(rx,-1);
 keys[spinKey]=true;poolDX=90;EQ(look(),0);assert(poolDX==90);run("\002F");axes(0,0,0,0);EQ(x,.75f);EQ(look(),0);
 run("\002FW");axes(0,-1,1,0);EQ(gas,0);EQ(y,0);EQ(x,.75f);
 run("\002FS");axes(0,1,0,1);EQ(brake,0);EQ(y,0);
 run("\002FW\001");axes(0,-1,1,0);EQ(gas,1);
 run("\002W");axes(0,-1,1,0);EQ(gas,1);EQ(y,-1);
 run("\002S");axes(0,1,0,1);EQ(brake,1);EQ(y,1);
 run("\002F");
 run("\002");axes(0,0,0,0);EQ(x,0);EQ(spinX,.75f);
 modal=false; run("\002F\004");EQ(spinX,0);run("\002P");assert(!poolLive&&!poolStick);
 ms+=1300;run("\002");assert(!poolLive);run("\002P");assert(poolLive);
 poolDX=40;run("\002W");assert(poolStick);focus=false;run("\002");assert(!poolLive&&!poolStick&&!poolCapture);focus=true;
 table=false;ms+=700;run("\002");assert(!poolLive&&!poolStick);
 run("\002P");poolDX=40;run("\002");assert(look()>0);run("\002\010");assert(!poolLive&&look()==0);
 run("\002");run("\002P");run("\002");axes(1,1,0,0);EQ(x,0);EQ(y,0);run("\002WD");axes(1,-1,0,0);EQ(sqrtf(x*x+y*y),1);
 run("\002\033");assert(!poolLive&&!poolStick);run("\002");
 modal=true;ms+=1200;run("\002P");assert(poolLive&&!golfLive);
 run("\002S");axes(0,.2f,0,0);assert(y>.94f);
 for(int i=0;i<30;i++){
    poolDX=40;run("\002F");assert(look()==0&&poolLive);
    poolDX=40;run("\002");assert(look()==0&&poolLive);
    poolDX=40;run("\002");assert(look()>0);
 }
 wheelRaw=120;run("\002F");assert(look()==0&&poolAim==39);
 wheelMsg=-120;run("\002");assert(poolAim==35);
 // Button-up before the next script tick must pass both sticks through.
 keys[2]=false;poolDX=130;rightInput(&ms,.4f,-.2f);EQ(rx,.4f);EQ(ry,-.2f);
 axes(.21f,.43f,0,0);EQ(x,.21f);EQ(y,.43f);
 modal=false;ms+=900;run("A");assert(poolLive&&!poolStick&&!poolCapture);
 int oldAim=poolAim;
 for(int j=0;j<8;j++){
    poolDX=100;poolDY=-50;wheelRaw=120;run("WF");assert(!aimCommand&&!strokeLocked&&!poolStick&&poolAim==oldAim);
    rightInput(&ms,.61f,-.47f);EQ(rx,.61f);EQ(ry,-.47f);
    axes(.25f,.55f,0,0);EQ(x,.25f);EQ(y,.55f);
    ms+=35000;modal=true;run("\002");assert(poolLive&&poolCapture&&!poolDX&&!poolDY);EQ(look(),0);
    poolDX=40;run("\002");assert(look()>0);
    poolDX=45;run("\002F");axes(0,0,0,0);EQ(x,.375f);
    run("\002A");axes(0,0,0,0);assert(x<0&&y!=0);float cross=y;
    run("\002A");axes(0,0,0,0);EQ(y,-cross);
    run("\002W");axes(0,0,0,0);EQ(y,-1);
    run("\002S");axes(0,0,0,0);EQ(y,1);
    run("\002D");axes(0,0,0,0);assert(x>0&&y!=0);
    modal=false;run("");assert(!mouseOn&&!poolCapture&&!spinX);
 }
 run("P");run("");assert(!poolLive);
 modal=true;ms+=1200;run("\002P");run("\002");assert(poolLive);
 rightInput(&ms,.61f,-.47f);EQ(rx,.61f);EQ(ry,-.47f);
 AimHistory hist={0};float tx=.5f,ty=.12f;
 smoothPool(&hist,1,50,&tx,&ty);EQ(ty,.12f);
 ty=-.12f;smoothPool(&hist,1,83,&tx,&ty);assert(ty<0&&ty>-.12f);
 tx=-.5f;ty=0;smoothPool(&hist,1,116,&tx,&ty);EQ(tx,-.5f);EQ(ty,0);
 tx=-.2f;smoothPool(&hist,2,149,&tx,&ty);EQ(tx,-.2f);
 poolDX=33;run("\002S");assert(strokeLocked&&look()==0);
 poolDX=20;run("\002");assert(look()==0);poolDX=10;run("\002W");assert(look()==0);
 ms+=230;poolDX=40;run("\002");assert(!strokeLocked&&look()==0);
 poolDX=10;run("\002");assert(look()>0);
 poolDX=30;run("\002\001");assert(strokeLocked&&look()==0);
 ms+=250;run("\002");assert(!strokeLocked&&look()==0);
 run("\020P");run("D");
 assert(placing&&!poolCapture&&!aimCommand&&!strokeLocked);
 run("\002\020P");ms+=300;run("\002");assert(!placing&&poolCapture);
 for(int rep=0;rep<15;rep++){
    run("\020P");run("W");assert(poolLive&&placing&&!strokeLocked&&!poolCapture&&!aimCommand);
    int before=poolAim;wheelRaw=-120;run("F");assert(!strokeLocked&&poolAim==before);
    rightInput(&ms,-.37f,.95f);EQ(rx,-.37f);EQ(ry,.95f);
    axes(.31f,-.23f,0,0);EQ(x,.31f);EQ(y,-.23f);
    for(int d=0;d<4;d++){
        run(directions[d]);axes(0,0,0,0);float ax=x,ay=y;
        EQ(fabsf(ax),.70710678f);EQ(fabsf(ay),.70710678f);
        run(directions[d]);axes(0,0,0,0);
        EQ(x+ax,xdir[d]*1.41421356f);EQ(y+ay,ydir[d]*1.41421356f);
    }
    ms+=310;run("\002");run("");assert(!aimCommand&&!poolCapture);
    rightInput(&ms,.21f,-.66f);EQ(rx,.21f);EQ(ry,-.66f);
    poolDX=123;poolDY=99;ms+=400;run("\002\020P");run("\002");assert(poolLive&&!placing);
    assert(!poolDX&&!poolDY&&!strokeLocked&&look()==0);
    poolDX=20;run("\002");assert(look()>0);
    poolDX=45;run("\002F");axes(0,0,0,0);EQ(x,.375f);EQ(look(),0);
    run("\002");poolDX=30;run("\002");assert(look()>0);
 }
 modal=false;ms+=930;run("W");assert(poolLive&&!poolStick&&!aimCommand);ms+=180001;run("");assert(!poolLive);
 rightInput(&ms,.3f,-.1f);EQ(rx,.3f);EQ(ry,-.1f);
 // A standalone Shift tap enters placement. WASD follows after release.
 for(int mode=0;mode<2;mode++){
    modal=mode;run("P");run("");
    run("\020W");run("W");assert(!placing&&!poolStick);
    run("\020");ms+=500;run("");assert(!placing);
    for(int j=0;j<8;j++){
        run("\020");run("");ms+=500;
        run(directions[j]);assert(placing&&autoPlace&&!poolCapture&&!aimCommand);
        axes(0,0,0,0);float ax=x,ay=y;
        assert(ax*ay!=0);run(directions[j]);axes(0,0,0,0);
        EQ(x+ax,xdir[j]*1.41421356f);EQ(y+ay,ydir[j]*1.41421356f);
        rightInput(&ms,.5f,.3f);EQ(rx,.5f);EQ(ry,.3f);
        run("");assert(placing&&poolLive);
        run("\002");assert(!placing&&poolCapture&&look()==0);
        poolDX=45;run("\002F");axes(0,0,0,0);EQ(x,.375f);run("");
    }
    run("\020");run("W");assert(placing);run("\001");assert(!placing&&!poolStick);
    run("\020");run("");run("\020");run("");assert(!placing);
    run("\020");run("");ms+=31000;run("");assert(!placing&&poolLive);
    ms+=100000;run("W");ms+=51000;run("W");assert(!poolLive);
    run("");
 }
 modal=true;run("P");run("");modal=false;combat=true;run("\020");run("");
 assert(!poolLive&&!poolStick&&!poolCapture);combat=false;run("");
 run("P");run("");car=true;run("");assert(!poolLive);car=false;run("");
 run("P");run("");assert(poolLive);poolDX=200;windowLost=true;
 rightInput(&ms,.68f,.17f);EQ(rx,.68f);EQ(ry,.17f);
 run("");assert(!poolLive&&!poolCapture&&!aimCommand&&!poolDX);
 modal=true;ms+=1200;run("");run("\020P");run("\001\002");assert(golfLive&&poolLive&&!poolStick&&!gymLive);
 poolDX=20;run("FW");assert(look()>0);axes(.4f,-.6f,.4f,.8f);EQ(x,.4f);EQ(y,-.6f);EQ(gas,.4f);EQ(brake,.8f);
 modal=false; ms+=3300;run("");assert(!poolLive&&!golfLive);
 run("\020P");run("");assert(golfLive&&!poolStick);
 run("P");run("");assert(!poolLive&&!golfLive);
 poolKeys=0;run("\002P");poolDX=120;run("\002");assert(look()==0);
 poolKeys=1;poolDX=-40;run("\002");assert(look()<0);
 run("\021\020P");assert(sportsDisabled&&!poolLive&&!poolStick&&look()==0&&!rightInstalled&&!mouseOn);
 rightInput(&ms,.63f,.19f);EQ(rx,.63f);EQ(ry,.19f);
 run("");ms+=1400;run("");assert(!poolLive);
 run("\020");assert(button(6,4)==4&&!swimCommand);
 underwater=true;ms+=200;run("");assert(!swimActive());
 run("\020");assert(swimActive()==1&&!button(6,4)&&button(9,0)==4096);
 axes(0,0,0,0);EQ(y,-1);
 run("W\020D");axes(1,-1,0,0);EQ(x,.70710678f);EQ(y,-.70710678f);
 run("Q\020");assert(button(3,2048)==2048&&!button(9,0)&&!button(6,4));axes(0,0,0,0);EQ(y,0);
 run(" \020");assert(button(7,16)==16&&!button(9,0));
 run("S\020");axes(0,1,0,0);EQ(y,1);assert(!button(9,0));
 run("\020");ms+=160;assert(!swimActive());run("\020");
 focus=false;run("\020");assert(!swimCommand);focus=true;run("\020");
 menuOpen=true;run("\020");assert(!swimCommand);menuOpen=false;run("");run("");
 swimMode=2;run("\020");assert(button(6,0)==4&&!button(9,0));
 swimMode=3;run("\020");assert(!button(6,4)&&!button(9,0));axes(0,0,0,0);EQ(y,-1);
 swimMode=0;run("\020");assert(!swimCommand&&button(6,4)==4);
 swimMode=1;run("\020");underwater=false;run("\020");assert(!swimCommand&&button(6,4)==4);
 run("");
 for(int j=0;j<INum;j++)iid[j]=100+j;
 idleReady=true;
 #define HOLD_IDLE() do{run("");run("\021");ms+=650;run("\021");}while(0)
 scene=0;HOLD_IDLE();assert(playing==I_WAIT);run("");assert(playing==I_WAIT);
 ms+=20000;run("");assert(playing==I_WAIT&&confirmedIdle);
 run("\021");assert(playing);ms+=800;run("\021");assert(!playing);
 HOLD_IDLE();assert(playing&&playing!=I_WAIT);run("A");assert(!playing);
 standingMode=0;HOLD_IDLE();assert(!playing);standingMode=2;
 scene=1;HOLD_IDLE();assert(playing==I_LEDGE);ms+=300;run("\021");assert(confirmedIdle);
 run("W\021");assert(!playing);run("\021");ms+=700;run("\021");assert(!playing);
 HOLD_IDLE();assert(playing&&playing!=I_LEDGE);run("");assert(playing);run("S");assert(!playing);
 scene=2;HOLD_IDLE();assert(playing==I_WALL);run("");ms+=2000;run("");assert(playing==I_WALL);
 playing=555;run("D");assert(playing==555);
 HOLD_IDLE();assert(playing==555);playing=0;
 scene=3;HOLD_IDLE();assert(playing==I_PANEL);run("");ms+=18000;run("");assert(playing==I_PANEL);
 scene=4;ms+=300;run("");assert(!playing);
 HOLD_IDLE();assert(!playing);
 scene=5;HOLD_IDLE();assert(playing==I_HOOD);run("");run("\021");ms+=650;run("\021");assert(!playing);
 for(scene=6;scene<=8;scene++){HOLD_IDLE();assert(!playing);}
 scene=9;HOLD_IDLE();assert(playing==I_RAIL);run("D");assert(!playing);
 railMode=0;HOLD_IDLE();assert(!playing);railMode=1;
 scene=10;HOLD_IDLE();assert(!playing);run("S");assert(!playing);
 idleMode=0;scene=1;HOLD_IDLE();assert(!playing);
 idleMode=2;run("I");ms+=700;run("I");assert(playing);run("");assert(playing);
 run("I");ms+=700;run("I");assert(!playing);idleMode=1;run("");
 scene=0;HOLD_IDLE();assert(playing);run("");playing=0;ms+=3000;run("");assert(!idleOwn);
 scene=1;HOLD_IDLE();assert(playing);menuOpen=true;run("");assert(!playing);menuOpen=false;run("");run("");run("");run("");
 run("\002 ");assert(!button(6,0)&&button(7,16)==16);
 run("\024 ");assert(!button(6,0)&&button(7,16)==16);run("");
 car=true;sea=true;driveWanted=steeringWanted=true;
 VehicleTune land=currentTune();
 run("W");assert(terrain==WATER&&settings.gas==100);
 run("WA ");assert(button(6,0)==4&&!button(7,16));axes(-.35f,0,1,0);EQ(x,-1);
 run("WD \020");assert(button(6,0)==4&&!button(7,16));axes(.35f,-1,1,0);EQ(x,1);EQ(y,0);EQ(gas,1);
 keys[2]=true;assert(!button(6,0)&&button(7,16)==16);keys[2]=false;
 run("W \002");assert(!button(6,0)&&button(7,16)==16);
 run("W \024");assert(!button(6,0)&&button(7,16)==16);
 run("S ");assert(button(6,0)==4);run("S");assert(!button(6,0));
 passenger=1;run("W ");assert(!button(6,0)&&button(7,16)==16);passenger=0;
 wheelRaw=-120;run("W");assert(settings.gas==96);
 setValue(STEERDEF,35,true);setValue(GASDEF,70,true);setValue(STOP_LO,25,true);
 run("\004");assert(settings.gas==70);run("");
 air=true;run("W");assert(terrain==AIR&&settings.gas==100&&limit==60);
 run("WA ");assert(!button(6,0)&&button(7,16)==16);
 wheelRaw=-120;run("W");assert(settings.gas==96);
 run("W\020");assert(airborne&&bypassed&&flightPitch);
 axes(0,-1,1,0);assert(fabsf(y)<1);
 air=false;run("W");assert(terrain==WATER&&limit==35&&settings.gas==70&&brakeLow==25);
 sea=false;run("");assert(terrain==LAND&&settings.gas==land.gas&&limit==land.steer&&brakeLow==land.brakeLo);
 uint64_t oldModel=model;planeId=heliId=0;sea=true;
 model=888;run("");assert(terrain==AIR);
 model=889;run("");assert(terrain==AIR);
 sea=false;model=oldModel;run("");assert(terrain==LAND);
 planeId=10;heliId=11;
 driveWanted=steeringWanted=air=false;run("");run("");
 // Cycle, paddle, brake, ride override and context isolation.
 model=0x70d54e4d43616bcbULL;run("W");assert(cycleLive);axes(.55f,0,1,0);EQ(x,.55f);EQ(y,-.60f);EQ(gas,0);
 wheelRaw=120;run("W");axes(0,0,1,0);EQ(y,-.64f);assert(cycleSpeed==64);
 run("W\020");axes(0,-1,1,0);EQ(y,-1);assert(button(6,0)==4&&button(7,0)==0);
 run("\020");axes(0,-1,0,0);EQ(y,0);assert(!button(6,0));
 run("W ");axes(-1,0,1,0);EQ(x,-1);EQ(y,-.64f);EQ(gas,0);EQ(brake,0);
 assert(!brakeSet&&!button(6,4)&&!button(5,0)&&button(7,0)==16);
 run("W \020");assert(button(6,0)==4&&!button(5,0)&&button(7,0)==16);
 run("W");assert(!button(5,0)&&!button(7,0));
 for(int j=1;j<=3;j++){jumpButton=j;run(" ");assert(button(j==1?7:j==2?3:2,0)==(j==1?16:j==2?2048:1024));}
 assert(bikeBrakeMode==1);jumpButton=1;run("W\021");axes(-1,1,1,0);EQ(x,-1);EQ(y,0);EQ(gas,1);EQ(brake,0);assert(!brakeSet&&!button(6,1));
 run("S\021");axes(1,1,0,1);EQ(x,1);EQ(brake,1);
 run("");assert(!brakeSet);
 bikeBrakeMode=0;run("\021");axes(1,0,0,0);EQ(brake,1);EQ(gas,0);assert(!brakeSet);
 bikeBrakeMode=2;run("W\020\021");axes(1,-1,0,0);EQ(x,1);EQ(y,0);EQ(gas,1);EQ(brake,1);assert(!button(6,4)&&!brakeSet);
 run("W");axes(1,0,1,0);EQ(gas,0);EQ(brake,0);EQ(y,-.64f);
 run("S");axes(0,0,0,1);EQ(brake,1);EQ(gas,0);
 run("\021");
 setValue(C_BRAKE_MODE,fields[C_BRAKE_MODE].initial,true);assert(bikeBrakeMode==1);
 focus=false;run("");assert(!cycleCommand&&!brakeSet);focus=true;run("");run("W");
 model=0x590417b30b283c70ULL;cycleEnabled=0;run("W");assert(kayakLive&&kayakGear==1);
 axes(0,0,1,0);EQ(y,-1);EQ(gas,0);
 run("W\020");assert(!button(7,16)&&button(6,0)==4);
 ms+=20;run("W\020");assert(!button(6,4));
 ms+=20;run("W\020");assert(button(6,0)==4);
 run("W");assert(!button(6,4)&&kayakGear==1);
 axes(.011f,-.8f,1,0);EQ(x,-.047f);EQ(y,-1);
 run("");axes(.01f,-.97f,0,0);EQ(x,.01f);EQ(y,-.97f);
 run("U");assert(!key('W'));axes(.008f,.008f,0,0);EQ(y,.008f);EQ(x,.008f);assert(button(6,4)==4);run("");
 assert(!padWrites);padAxis[0]=-.75f;run("W");run("W");assert(!padWrites);
 run("W");run("W");assert(padWrites==1&&padAction==0x8A81C00Cu&&padValue==-1);
 run("U");run("U");run("S");run("W ");run("");assert(padWrites==1);
 padAxis[0]=0;padAxis[1]=.9f;kayakGear=2;
 for(int i=0;i<4;i++)run("W");
 assert(padWrites==2&&padAction==0xFDA83190u&&padValue==1);
 for(int j=0;j<=3;j+=3){kayakGear=j;for(int i=0;i<5;i++)run("W");}
 assert(padWrites==2);kayakGear=1;padAxis[1]=0;run("");
 padReject=1;padAxis[0]=-.9f;for(int i=0;i<10;i++)run("W");
 assert(padWrites==5&&!kayakSet);axes(0,0,1,0);EQ(y,-1);assert(!button(6,0));
 padReject=0;padAxis[0]=0;run("");
 run("WD");axes(1,0,1,0);assert(x>0&&y==-1.f);
 run("\021A");assert(button(7,0)==16&&!button(6,4)&&!button(9,4096));
 wheelRaw=-120;run("W");assert(kayakGear==0);
 for(int j=0;j<40;j++){run("W");axes(0,0,1,0);EQ(y,-.65f);EQ(gas,0);assert(!button(6,4));}
 for(int j=2;j<=3;j++){
    wheelRaw=j==2?240:120;run("W");assert(kayakGear==j&&button(6,0)==4);
    axes(0,0,1,0);EQ(y,-1);
    EQ(x,j==2?-.047f:0.f);
    int period=j==2?330:120;
    ms+=period-70;run("W");assert(!button(6,0));
    run("W");assert(button(6,0)==4);
 }
 for(int j=0;j<4;j++){
    kayakGear=j;run("");run("W");axes(0,0,0,0);
    EQ(y,j==0?-.65f:-1.f);assert(button(6,0)==(j>=2?4:0));
    run("W ");axes(0,0,0,0);EQ(y,0);assert(!button(6,0));
 }
 run("S");axes(0,0,1,0);EQ(gas,0);EQ(brake,1);assert(!button(6,0));
 boatSpeed=3;run("W ");axes(0,0,1,0);EQ(brake,1);EQ(gas,0);assert(!button(7,16)&&!brakeSet);
 boatSpeed=.3f;run(" ");axes(0,0,0,1);EQ(brake,0);
 boatSpeed=2;run(" ");axes(0,0,0,1);EQ(brake,0);
 run("\004");assert(kayakGear==1&&cycleSpeed==64);
 kayakShift=1;run("W\021");assert(button(6,0)==4&&!button(7,0));
 run("\020D");assert(button(7,0)==16&&!button(6,4));kayakShift=0;
 kayakEnabled=0;run("W");assert(!cycleCommand&&!kayakLive&&!active);
 kayakEnabled=1;run("W");assert(kayakLive);
 menuOpen=true;run("");assert(!cycleCommand);menuOpen=false;run("");run("");run("");
 cycleEnabled=1;model=999;run("W");
 wheelRaw=-12000;run("W");assert(cycleSpeed==48);axes(0,0,1,0);EQ(y,-.48f);setValue(C_SPEED,20,false);assert(cycleSpeed==48);wheelRaw=12000;run("W");assert(cycleSpeed==100);
 run("\004");assert(cycleSpeed==60);run("");run("W");ms+=200;assert(!rideCommand());axes(0,0,1,0);EQ(y,0);EQ(gas,1);
 model=999;run("W");assert(detectedRide==1);
 model=42;run("W");assert(button(6,4)==4&&button(7,16)==16);assert(!cycleLive&&!cycleCommand);axes(.5f,0,1,0);EQ(gas,1);EQ(y,0);
 rideOverride=2;run("W");assert(cycleLive);car=false;run("");assert(!rideOverride&&!cycleLive);
 car=true;run("");run("");
 // Menu navigation, pointer drag, click, rebinding, collisions and defaults.
 run("\021\020M");assert(opened&&panelInput&&!request&&!stickCommand);run("");
 windowLost=true;run("");assert(!opened&&!panelInput);
 run("");assert(!blockPanelTriggers);run("\021\020M");run("");assert(opened&&panelInput);
 axes(0,0,1,1);EQ(gas,0);EQ(brake,0);
 mx=943;my=400;run("\001");assert(scale==50);
 mx=1157;run("\001");assert(scale==175);run("");
 my=455;mx=1050;run("\001");run("");assert(opacity==55);
 for(int j=0;j<TAB_COUNT;j++){
    mx=TAB_X+j*TAB_STEP+TAB_WIDTH/2;my=340;run("\001");run("");assert(page==tabOrder[j]);
    mx+=TAB_WIDTH/2+2;run("\001");run("");assert(page==tabOrder[j]);
 }
 mx=TAB_X+TAB_STEP*2+35;my=340;run("\001");run("");assert(page==8&&countRows()==9);
 mx=770;my=376;run("\001");run("");assert(terrain==WATER&&defaults.gas==70);
 mx=881;run("\001");run("");assert(terrain==AIR&&defaults.gas==50);
 mx=660;run("\001");run("");assert(terrain==LAND);
 mx=943;my=406;run("\001");mx=1157;run("\001");run("");assert(gasLow==100&&gasHigh==100&&gasAt(5)==100);
 mx=1157;run("\001");mx=943;run("\001");run("");assert(gasLow==5);
 my=455;mx=1022;run("\001");mx=1157;run("\001");run("");assert(brakeLow==100&&settings.brake==100);
 mx=655;run("\001");run("");assert(brakeLow==40&&brakeHigh==100);
 mx=1157;run("\001");mx=1067;run("\001");run("");assert(brakeHigh==60);
 mx=824;my=811;run("\001");run(""); assert(brakeHigh==60);run("\001");run("");assert(brakeHigh==100);
 mx=TAB_X+TAB_STEP*5+35;my=340;run("\001");run("");assert(page==4);
 poolAim=92;poolSpin=85;mx=655;my=457;run("\001");run("");assert(poolAim==100&&poolSpin==85);
 mx=864;my=811;run("\001");run("");assert(tabConfirm>ms);run("\001");run("");assert(poolSpin==50);
 mx=TAB_X+TAB_STEP*3+35;my=340;run("\001");run("");assert(page==2);
 my=455;mx=1110;run("\001");run("");assert(preset==1);
 mx=TAB_X+TAB_STEP*1+35;my=340;run("\001");run("");assert(page==1&&countRows()==9&&fieldAt(1)==SPRINT_PACE);
 mx=TAB_X+TAB_STEP*8+35;my=340;run("\001");run("");assert(page==6&&countRows()==8);
 mx=1160;my=405;run("\001");run("");assert(idleMode==2);
 mx=655;run("\001");run("");assert(idleMode==1);
 mx=1160;my=454;run("\001");run("");assert(standingMode==0);
 mx=824;my=811;run("\001");run("");assert(tabConfirm>ms);run("\001");run("");assert(standingMode==2);
 mx=TAB_X+TAB_STEP+35;my=340;run("\001");run("");
 mx=1050;my=448;run("\001");run("");assert(sprintPct>=49&&sprintPct<=51);
 mx=655;run("\001");run("");assert(sprintPct==100);
 mx=1160;my=490;run("\001");run("");assert(swimMode==2);
 mx=655;run("\001");run("");assert(swimMode==1);
 mx=TAB_X+TAB_STEP*4+35;my=340;run("\001");run("");assert(page==3&&countRows()==6);
 mx=TAB_X+TAB_STEP*6+35;my=340;run("\001");run("");assert(page==5&&countRows()==7);
 cycleSpeed=52;mx=655;my=457;run("\001");run("");assert(cycleSpeed==60);
 mx=TAB_X+TAB_STEP*7+35;my=340;run("\001");run("");assert(page==10&&countRows()==5);
 mx=1250;my=457;run("\001");run("");assert(kayakGear==2&&cycleSpeed==60);
 mx=655;run("\001");run("");assert(kayakGear==1);
 mx=TAB_X+TAB_STEP*10+35;my=340;run("\001");run("");assert(page==7);
 assign(POOL_BIND,'O');mx=1270;my=408;run("\001");run("");assert(poolKey=='P'&&capture==-1);
 mx=768;my=408;run("\001");run("");assert(capture==UI_MENU);
 run("W");run("");assert(conflict&&capture==UI_MENU);
 run("u");run("");assert(menuKey==117&&capture<0);
 run("u");assert(!opened&&!panelInput);run("");run("u");assert(opened);run("");
 mx=716;my=808;run("\001");run("");run("\001");run("");
 assert(gymLevel==50&&menuKey==MENU_CHORD&&scale==100&&opacity==70&&preset==0);
 mx=1140;my=800;clickEvent=true;run("\002");assert(!opened&&!panelInput&&closeGuard);
 rightInput(&ms,.6f,-.3f);EQ(rx,.6f);EQ(ry,-.3f);
 axes(0,0,1,1);EQ(gas,0);EQ(brake,0);
 run("");axes(0,0,1,1);EQ(gas,1);EQ(brake,1);
 // Shared mode: first gameplay frame, master off, steering independent.
 assert(sharedZ&&idleProps&&startOn&&masterOn);
 car=false;run("");run("");assert(active);run("Z");run("");assert(!active&&!masterOn);
 car=true;model=0x70d54e4d43616bcbULL;run("W");assert(!cycleLive&&!active);
 steeringWanted=true;run("D");assert(steering&&!active);
 run("Z");run("");assert(masterOn&&cycleLive&&steering);
 run("Z");run("");assert(!masterOn&&!cycleLive&&steering);
 model=42;run("Z");run("");assert(masterOn&&active);
 runningEngine=1;settings.gas=50;
 setValue(GAS_LO,100,true);run("W");axes(0,0,1,0);EQ(gas,1);
 run("S");axes(0,0,0,1);EQ(brake,.68f);
 setValue(GAS_LO,5,true);setValue(STOP_LO,100,true);run("W");axes(0,0,1,0);EQ(gas,.50f);
 run("S");axes(0,0,0,1);EQ(brake,1);
 setValue(STOP_LO,40,true);setValue(GAS_HI,60,true);
 run("W");axes(0,0,1,0);EQ(gas,.31f);
 char readout[80];feedback=GAS;shownAt=ms;
 assert(caption(readout,sizeof readout,(Input){.vehicle=true,.driveMod=true},ms)>0&&strstr(readout,"GAS 31%   BRAKE 68%"));
 setValue(GAS_HI,100,true);car=false;run("");run("Z");ms+=320;run("Z");assert(meter&&masterOn);run("");assert(masterOn);
 int priorWalk=settings.walk;
 run("\021");run("");assert(settings.walk==priorWalk);
 #define CHANGE_POSE() do{ms+=800;run("\021");run("");assert(!playing&&exitAt);run("");ms+=200;run("");assert(playing);}while(0)
 scene=5;vehicleMode=1;idleProps=0;HOLD_IDLE();run("");assert(playing==I_HOOD);
 run("\021");assert(!button(9,4096));run("");assert(queued&&playing==I_HOOD);
 ms+=700;run("");assert(!playing&&exitAt);
 run("\021");run("");assert(queued);ms+=300;run("");assert(playing&&playing!=I_HOOD);
 ms+=800;run("");assert(exitAt);run("A");ms+=500;run("");assert(!playing&&!idleOwn&&!queued);
 scene=2;HOLD_IDLE();run("");ms+=800;run("\021");run("");assert(exitAt);
 playing=555;run("");assert(playing==555&&!idleOwn);playing=0;
 vehicleMode=2;idleProps=1;
 int surfaces[]={0,2,3,5,9,1},sizes[]={12,4,6,5,5,4};
 for(int i=0;i<6;i++){
   scene=surfaces[i];HOLD_IDLE();run("");assert(playing);
   unsigned list[12]={playing};
   for(int k=1;k<sizes[i];k++){
     CHANGE_POSE();
     for(int j=0;j<k;j++)assert(playing!=list[j]);
     list[k]=playing;
   }
   if(i<6){run("W");assert(!playing);}
 }
 run("Z");run("");assert(!masterOn&&!playing);run("Z");run("");assert(masterOn);
 car=true;run("");
 for(int shape=0;shape<4;shape++){
    preset=shape;limit=50;clearSteer();keys['D']=true;steerTick(ms);
    ms+=95;float expected[]={.625f,.578125f,.53125f,.71875f};EQ(steeringAxis(1),expected[shape]);
    keys['D']=false;clearSteer();
 }
 releaseMs=0;keys['D']=true;steerTick(ms);EQ(steeringAxis(1),.5f);
 keys['D']=false;EQ(steeringAxis(0),0);clearSteer();
 run("Z");run("W");err=true;run("W");assert(failed&&!request);
 rejectLook=true;assert(startPad(&img)&&!rightInstalled);
 puts("PASS GK1000");
}
