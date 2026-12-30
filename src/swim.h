// Only publish from a live gameplay tick. The pad thread never invokes natives.
static int swimMode=1;
static _Atomic uint64_t swimCommand;
static bool swimTicked,swimHeld;
static unsigned swimActive(void){
    uint64_t c=atomic_load(&swimCommand);
    if(!c||GetTickCount64()-(c>>8)>135||atomic_load(&windowLost)||
       atomic_load(&blockPanelTriggers)||!key(bypassKey)||!focused())return 0;
    return c&255;
}
static bool swimForward(void){
    return !key('Q')&&!key(32)&&!key(backKey);
}
static void swimStick(float *x,float *y){
    if(!swimForward())return;
    *x=fmaxf(-1,fminf(1,*x));
    float scale=1.f/sqrtf(1+(*x)*(*x));
    *x*=scale;
    *y=-scale;
}
static uint32_t swimButton(unsigned mode,unsigned button,uint32_t down){
    // Remove the runner's Shift -> A. Leave the player's depth controls alone.
    if(button==6&&key(16))down=0;
    if(swimForward()){
        if(mode==1&&button==9)return 0x1000;
        if(mode==2&&button==6)return 4;
    }
    return down;
}
