// Right stick for radio, D-pad for shops. No synthetic Windows keys.
// All queue state belongs to the script thread except the published pulse.
static int navQueue,navContext;
static bool navListening,navHeld;
static uint64_t navNext,leftSince;
static bool radioFallback;
static int navArrow;
// One step per physical press. Sample before any early return so a
// held key cannot become a new press when focus or a menu changes.
static int radioArrowEdge(void){
    static unsigned last;
    unsigned held=(key(38)?1u:0u)|(key(40)?2u:0u);
    unsigned pressed=held&~last;
    last=held;
    return held==3?0:pressed==1?1:pressed==2?-1:0;
}
static void cancelNav(void){
    if(navContext)atomic_store(&navPulse,0);
    navContext=navQueue=0;navHeld=false;navNext=0;
}
static void menuWheel(enum Screen ui,uint64_t now){
    if(!navMode||!guard||meter||closeGuard||poolLive||gymLive)return;
    if(!key(37))leftSince=0;
    else if(!leftSince)leftSince=now;
    // Some builds expose a separate in-car overlay outside Quick Select.
    // Only a deliberate Left hold can substitute for a missing HUD flag.
    radioFallback=!quickVisible&&leftSince&&now-leftSince>=400;
    int target=0,steps=wheelNotches;
    if(ui==SHOP&&navMode==2&&buttonReady)target=2;
    else if((ui==WORLD||ui==MODAL)&&radioHeld()){
        navListening=true;
        if(navArrow)steps=navArrow;
        if(!steps&&navContext!=1)return;
        if(!quickVisible&&!radioFallback){cancelNav();return;}
        Pair p,v;
        if(!call(ped,0,0,0,0,&p)||!(p.lo||p.hi)||!call(vehicle,5,p.lo,p.hi,0,&v)||!v.lo){cancelNav();return;}
        if(!rightInstalled){
            if(steps)note("GK1000: radio right stick unavailable");
            cancelNav();return;
        }
        if(steps&&!navContext)
            note(radioFallback?"GK1000: radio Left hold, right stick":"GK1000: radio quick select, right stick");
        target=1;
    }
    if(!target)return;
    navListening=true;
    if(target!=navContext){cancelNav();navContext=target;}
    if(steps){
        if((navQueue<0)!=(steps<0))navQueue=0;
        navQueue+=steps;
        if(navQueue>6)navQueue=6;
        if(navQueue< -6)navQueue=-6;
        wheelDelta=wheelNotches=0;
    }
    if(!navQueue&&!navHeld&&target==1){cancelNav();return;}
    if(now<navNext)return;
    if(navHeld){
        atomic_store(&navPulse,0);navHeld=false;navNext=now+40;
    }else if(navQueue){
        unsigned dir=navQueue>0?12:14;
        navQueue+=navQueue>0?-1:1;
        navHeld=true;navNext=now+65;
        atomic_store(&navPulse,((now+100)<<8)|(target==1?(radioFallback?48u:16u):0u)|dir);
    }
}
