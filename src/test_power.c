#define main regressionSuite
#include "test.c"
#undef main
int main(void){
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=lookup,.invoke_native=invoke,
 .query_capability=cap,.register_hook=attach,.unregister_hook=detach};
 h=&host;
 for(int split=0;split<2;split++)for(int bits=0;bits<8;bits++){
    sharedZ=!split;setValue(DEFAULT_ON,2,false);restoreModes(bits);
    assert(steeringWanted==!!(bits&4));
    assert(walkWanted==!!(bits&1)&&driveWanted==!!(bits&(split?2:1)));
    assert(modeBits()==(split?bits:((bits&4)|((bits&1)?3:0))));
    for(int launch=0;launch<2;launch++){
        setValue(DEFAULT_ON,launch,false);restoreModes(bits);
        assert(walkWanted==launch&&driveWanted==launch&&steeringWanted==!!(bits&4));
    }
 }
 sharedZ=true;startOn=2;restoreModes(99);assert(modeBits()==3);
 restoreModes(4);run("");run("");run("\021\020G");run("");run("\021\020G");run("");
 assert(!disabled&&!masterOn&&steeringWanted);
 startOn=1;restoreModes(3);run("");run("");
 assert(sigEnabled==2&&!disabled&&powerKey==POWER_CHORD&&bootEnabled);
 // Reproduce an off Z master followed by three complete power cycles.
 run("v");run("");assert(!opened&&menuKey==MENU_CHORD);
 assign(UI_MENU,96);run("\021\020M");run("");assert(!opened);
 run("`");run("");assert(opened);run("`");run("");assert(!opened);assign(UI_MENU,MENU_CHORD);
 settings.walk=44;settings.gas=50;syncBrake(&settings);runningEngine=1;
 for(int j=0;j<3;j++){
    car=false;run("");run("");run("Z");run("");assert(!masterOn);
    run("\021\020G");run("");assert(disabled&&!request);
    run("\021\020G");run("");run("W");assert(masterOn&&active&&!disabled&&walkLimit==44&&request);
    axes(0,-1,0,0);EQ(y,-walkPressure(44));
    car=true;run("");run("W");axes(0,0,1,0);EQ(gas,.50f);
 }
 setValue(DRIVE_ON,0,true);run("W");axes(0,0,1,0);EQ(gas,1);
 run("\021\020G");run("");run("\021\020G");run("");assert(!driveAllowed);
 setValue(DRIVE_ON,1,true);
 car=false;run("");run("");setValue(WALK_ON,0,true);run("W");assert(!walkLimit);
 run("\001\002");run("\001\002Z");assert(gymManual&&gymOwned);
 run("R");run("");assert(!gymLive&&masterOn);
 setValue(WALK_ON,1,true);
 car=true;run("");run("");
 setValue(SIGNALS,0,true);run("");driverReads=0;
 run("Q");assert(button(3,2048)==2048);run("");assert(!writes&&!driverReads);
 setValue(SIGNALS,1,true);assign(SIG_LEFT,'N');assign(SIG_RIGHT,'M');
 run("Q");assert(button(3,2048)==2048);run("");assert(!writes);
 run("N");run("");assert(lights==2);run("M");run("");run("");assert(lights==1);
 assert(!bindOK(POWER_BIND,'N'));assert(bindOK(SIG_RIGHT,119));
 assert(upgradePower(119,false)==POWER_CHORD&&upgradePower(119,true)==119&&upgradePower(120,false)==120);
 run("w");run("");run("G");run("\021G");run("\020G");run("");assert(!disabled);
 steeringWanted=driveWanted=walkWanted=masterOn=true;
 run("\021\020G");assert(disabled&&!lights&&!request&&!mouseOn);
 run("\021\020G");assert(disabled);run("");
 int count=driverReads;
 for(int j=0;j<500;j++){run("QMNW");axes(.2f,.4f,.6f,.8f);EQ(x,.2f);EQ(y,.4f);EQ(gas,.6f);EQ(brake,.8f);assert(button(3,2048)==2048);}
 assert(count==driverReads&&steeringWanted&&driveWanted&&walkWanted);
 run("");run("\021\020G");assert(!disabled);run("");run("\021\020M");assert(opened);
 run("");run("\021\020G");assert(disabled&&!opened&&!panelInput&&!blockPanelTriggers);
 run("");run("\021\020G");run("");run("");assert(!disabled);
 run("\021\020M");run("");assert(opened);
 mx=TAB_X+TAB_STEP*2+32;my=340;run("\001");run("");assert(page==8);
 mx=1140;my=714;run("\001");run("");assert(sigEnabled==0);
 run("\001");run("");assert(sigEnabled==1);
 mx=TAB_X+TAB_STEP*10+32;my=340;run("\001");run("");assert(page==7);
 mx=1200;my=564;run("\001");run("");assert(capture==POWER_BIND);
 run("x");run("x");run("");assert(!disabled&&powerKey==120&&capture<0);
 run("\021\020M");run("");run("");assert(!opened);
 run("w");assert(!disabled);run("");run("x");assert(disabled);
 run("");run("x");run("");assert(!disabled);
 for(int i=0;i<INum;i++)iid[i]=100+i;
 puts("PASS power / dedicated signals");
}
