#define main regressionSuite
#include "test.c"
#undef main
static unsigned cameraCalls,checks;

static float camPitch=.25f,camYaw=-1.f;
static vise_status_t camLookup(void *u,vise_str_view_t n,uint64_t *id){
 if(!strcmp(n.data,"ENTITY::GET_ENTITY_SPEED"))*id=303;
 else if(!strcmp(n.data,"CAMERA::GET_GAMEPLAY_CAM_RELATIVE_HEADING"))*id=300;
 else if(!strcmp(n.data,"CAMERA::GET_GAMEPLAY_CAM_RELATIVE_PITCH"))*id=301;
 else if(!strcmp(n.data,"CAMERA::_CAM_SET_GAMEPLAY_RELATIVE_HEADING_AND_PITCH"))*id=302;
 else return lookup(u,n,id);
 return VISE_OK;
}
static vise_status_t camInvoke(void *u,uint64_t id,vise_native_ctx_v1 *c){
 if(id==303){c->returns[0]=0;return VISE_OK;}
 if(id==20||id==21)checks++;
 if(id>=300&&id<=302)cameraCalls++;
 if(id==300||id==301){assert(!c->arg_count);memcpy(c->returns,id==300?&camYaw:&camPitch,4);}
 else if(id==302){
    assert(c->arg_count==3&&!c->args[2]);
    memcpy(&camYaw,c->args,4);memcpy(&camPitch,c->args+1,4);
 }else return invoke(u,id,c);
 return VISE_OK;
}
int main(void){
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=camLookup,.invoke_native=camInvoke,
 .query_capability=cap,.register_hook=attach,.unregister_hook=detach};
 h=&host;car=false;run("");run("");run("W");run("");assert(rightInstalled);
 sharedZ=true;masterOn=walkWanted=driveWanted=true;
 assert(wheelOnly&&pressureStep==5);
 int base=checks;
 for(int i=0;i<50;i++){run("F");run("");run("E");run("");run("\001");run("");}
 assert(checks==base);
 modal=true;run("");
  run("Z");ms+=300;run("Z");assert(meter&&!locked&&!leftMeter);
 motion=-400;wheelRaw=1200;run("Z");assert(percent==50);
 rightInput(&ms,.33f,-.7f);EQ(rx,.33f);EQ(ry,-.7f);
 run("ZX");ms+=300;run("ZX");assert(leftMeter);
 assert(testGaugeY[0]-testGaugeY[1]==68&&testGaugeAlpha[0]==1&&testGaugeAlpha[1]==1);
 wheelRaw=480;run("ZX");axes(0,0,1,1);EQ(gas,.5f);EQ(brake,.2f);
 run("ZX\004");assert(!leftMeter);run("ZX");
 wheelRaw=-240;run("ZX");axes(0,0,1,1);EQ(gas,.4f);EQ(brake,.2f);
 char trim[]={'Z','X',plusKey,0};run(trim);run("ZX");axes(0,0,1,1);EQ(gas,.4f);EQ(brake,.25f);
 run("X");assert(leftMeter&&pressures[0].fade>ms&&!pressures[0].live);
 axes(0,0,0,0);EQ(gas,0);EQ(brake,.25f);
 wheelRaw=120;run("X");assert(percent==30);run("");
 assert(!meter&&!request&&pressures[1].fade>ms);
 assert(testGaugeAlpha[0]>0&&testGaugeAlpha[1]>0);
 ms+=500;run("");assert(testGaugeAlpha[1]>0&&testGaugeAlpha[1]<.75f);
 ms+=350;run("");assert(!testGaugeAlpha[0]&&!testGaugeAlpha[1]);assert(pressures[1].fade<ms);
 run("Z");run("");assert(meter&&locked);run("Z");run("");assert(!meter);
 modal=false;minigameInstance=false;car=true;run("");run("");
 run("XZ");ms+=300;run("XZ");assert(meter&&!leftMeter);
 wheelRaw=240;run("XZ");axes(0,0,1,1);EQ(gas,.1f);EQ(brake,0);
 rightInput(&ms,.33f,-.7f);EQ(rx,.33f);EQ(ry,-.7f);
 run("Z");axes(0,0,1,.7f);EQ(gas,.1f);EQ(brake,.7f);
 focus=false;run("Z");assert(!meter&&!request&&!pressures[0].fade);
 focus=true;run("");run("");assert(masterOn);
 wheelOnly=false;wheelStep=0;pressureStep=7;
 run("X");ms+=300;run("X");motion=-225;run("X");assert(percent==50);
 wheelRaw=120;run("X");assert(percent==57);
 rightInput(&ms,-.4f,.8f);EQ(rx,-.4f);EQ(ry,.8f);
 run("");assert(cameraCalls==0);assert(!meter&&masterOn);
 run("\021\020M");run("");assert(opened);
 for(int i=0;i<180;i++){run("");rightInput(&ms,.4f,.8f);EQ(rx,0);EQ(ry,0);}
 focus=false;rightInput(&ms,.4f,.8f);EQ(rx,.4f);EQ(ry,.8f);focus=true;
 ms+=201;rightInput(&ms,.4f,.8f);EQ(rx,.4f);EQ(ry,.8f);
 run("");rightInput(&ms,.4f,.8f);EQ(rx,0);EQ(ry,0);
 run("\021\020M");assert(!opened&&closeGuard&&!panelLookUntil);
 rightInput(&ms,-.4f,.8f);EQ(rx,-.4f);EQ(ry,.8f);
 run("");assert(!opened&&!cameraCalls);
 rightInput(&ms,-.4f,.8f);EQ(rx,-.4f);EQ(ry,.8f);
 for(unsigned j=0;j<10000;j++){
    run("");run("\021\020M");run("");assert(opened&&panelInput);
    rightInput(&ms,.25f,-.5f);EQ(rx,0);EQ(ry,0);
    switch(j%8){
      case 0: run("\021\020M");break;
      case 1: run("\033");break;
      case 2: mx=1140;my=800;clickEvent=true;run("\001");break;
      case 3: mx=1250;my=270;clickEvent=true;run("\002");break;
      case 4: focus=false;run("");focus=true;break;
      case 5: windowLost=true;run("");break;
      case 6: run("\021\020G");assert(disabled);break;
      case 7: ms+=201;rightInput(&ms,.25f,-.5f);EQ(rx,.25f);EQ(ry,-.5f);run("\021\020M");break;
    }
    assert(!opened&&!panelInput&&!panelLookUntil);
    rightInput(&ms,.25f,-.5f);EQ(rx,.25f);EQ(ry,-.5f);
    run("");if(disabled){run("\021\020G");run("");}
    run("");assert(!blockPanelTriggers&&!disabled&&!closeGuard);
    rightInput(&ms,-.75f,.5f);EQ(rx,-.75f);EQ(ry,.5f);
 }
 puts("PASS 10000 camera recovery cycles, dual RT/LT, switch, trim, fading, camera passthrough, panel, focus and latch");
}
