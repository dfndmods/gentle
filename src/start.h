// Only change the outgoing throttle cap. Never write the assist to saved settings.
static bool firstPull=true,starting,timedOut;
static uint64_t startTime;
static void leaveVehicle(void){
    firstPull=true;starting=false;timedOut=false;
}
static int engineState(Pair player){
    if(!carId||!engineId)return -1;
    vise_native_ctx_v1 get={.size=sizeof get,.arg_count=3,.args={player.lo,player.hi,0}};
    if(h->invoke_native(h->ctx,carId,&get)!=VISE_OK||
       !(get.returns[0]||get.returns[1]))return -1;
    vise_native_ctx_v1 check={.size=sizeof check,.arg_count=2,.args={get.returns[0],get.returns[1]}};
    if(h->invoke_native(h->ctx,engineId,&check)!=VISE_OK)return -1;
    return (uint32_t)check.returns[0]!=0;
}
// A stopped engine gets the runner's normal W signal, with no simulated
// throttle or extra key presses. Only cap once the engine is running.
static unsigned startCap(Pair player,unsigned selected,Input i,uint64_t now){
    if(!i.w)timedOut=false;
    if(!assist||!selected||selected>=50||i.s){
        starting=false;
        if(i.w&&!i.s)firstPull=false;
        return selected;
    }
    int state=engineState(player);
    if(state==1){
        starting=false;firstPull=false;
        return selected;
    }
    if(state==0&&(!i.w||!timedOut))firstPull=true;
    if(!firstPull)return selected;
    // Arm before W so even the first input callback can pass through.
    if(!i.w){starting=false;return 100;}
    if(!starting){
        starting=true;startTime=now;
    }
    // A missing or stale reading must not leave full throttle active.
    if(now-startTime>=(state<0?500u:2000u)){
        firstPull=false;starting=false;timedOut=true;
        return selected;
    }
    return 100;
}
