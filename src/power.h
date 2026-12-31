// Only the script thread releases game-owned tasks. Pad callbacks bypass
// immediately, even if closing the panel needs a preferences write.

static void cancelIndicators(void){
    if(sigLit){
        Pair p,ride;
        if(cycleRead(ped,(Pair){0},0,0,&p)&&sigDriver(p,&ride)&&sameRide(ride,sigLast))
            sigWrite(ride,sigLit,false);
    }
    sigLit=sigNext=sigTap=sigEdge=0;sigChord=false;
    atomic_store(&sigGate,0);atomic_store(&sigPassE,false);
}
static bool powerInput(uint64_t now){
    bool held=powerKey==POWER_CHORD?(key('G')&&key(17)&&key(16)):key(powerKey);
    bool press=held&&!powerWasDown&&capture<0&&focused();
    powerWasDown=held;
    if(press){
        if(!disabled){
            disabled=true;
            if(opened)finishMenu();
            closeGuard=false;atomic_store(&blockPanelTriggers,false);
            cancelIndicators();cancelNav();leftSince=0;navListening=false;
            masterPending=false;publish(0,0,0,0);off();
            idleRelease();atomic_store(&idleCtrlUntil,0);
            cycleStop();rideOverride=0;requireRelease=false;rerackedUntil=0;manualUntil=0;swimHeld=false;atomic_store(&swimCommand,0);
            atomic_store(&flightPitch,false);poolOff();gymCancel();gymManual=false;
            if(gymSaveAt){saveGym();gymSaveAt=0;}
            if(extraSave){saveExtras();extraSave=0;}
            if(dirty||modesDirty)saveChanges();
            endMouse();mouseOn=false;flushWheel();
            showOff("GENTLE OFF",now);note("GK1000: plugin off");
        }else{
            if(sharedZ&&startOn!=RESUME_ASSISTS)masterOn=walkWanted=driveWanted=true;
            suspended=false;clearTicks=0;masterPending=false;revalidate=true;
            menuDown=menuHeld();poolPrev=key(poolKey);
            prevDrive=prevWalk=zWasDown=xWasDown=steerPrev=middleWasDown=true;
            idleSpent=idleHeld();focusLost=true;sigSample();radioArrowEdge();
            atomic_store(&middleEvent,false);atomic_store(&clickEvent,false);
            flushWheel();disabled=false;showOff("GENTLE ON",now);render((Input){0},now);note("GK1000: plugin on");
        }
    }
    if(disabled&&offText&&now<offUntil&&focused())render((Input){0},now);
    return disabled;
}
