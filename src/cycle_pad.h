// Both native runners submit Shift as negative left-stick Y in a driving
// seat. Space is pad A on land, X on water. Remap only for a live ride.
typedef void (VISE_CALL *CycleButtonFn)(void*,uint32_t,uint32_t);
static void *buttonNext;
static _Atomic uint64_t idleCtrlUntil;
static vise_handle_t buttonHandle;
static bool buttonReady;
static _Atomic uint64_t cycleCommand;
#include "swim.h"
static unsigned rideCommand(void){
    uint64_t c=atomic_load(&cycleCommand);
    if(!c||GetTickCount64()-(c>>16)>135||atomic_load(&windowLost)||
       atomic_load(&blockPanelTriggers)||!focused())return 0;
    return c&65535;
}

// The old Space action stays on water. On land Space becomes a hop.
enum { WATER_RIDE=1<<11, BRAKE_LT=1<<12, BRAKE_RT=1<<10 };
static bool brakeDown(unsigned c){
    return key((c&WATER_RIDE)?cycleJumpKey:cycleBrakeKey);
}
static bool pedalDown(unsigned c){
    return key(forwardKey)&&!key(backKey)&&!brakeDown(c);
}
static void VISE_CALL cycleButton(void *pad,uint32_t button,uint32_t down){
    if(atomic_load(&disabled)){((CycleButtonFn)buttonNext)(pad,button,down);return;}
    if(!down&&(button==12||button==14)){
        uint64_t pulse=atomic_load(&navPulse);
        if((pulse&15)==button&&GetTickCount64()<(pulse>>8)&&
           !(pulse&16)&&!atomic_load(&windowLost)&&
           !atomic_load(&blockPanelTriggers)&&focused())down=button==12?0x40:0x80;
    }
    // E doubles as horizontal D-pad. Defer a lone keyboard E until
    // it becomes a hold. Let real arrow keys and swap chords through.
    if(down&&(button==13||button==15)&&key('E')&&!key('Q')&&!atomic_load(&sigPassE)&&
       GetTickCount64()<atomic_load(&sigGate)&&!atomic_load(&windowLost)&&
       !atomic_load(&blockPanelTriggers)&&!key(9)&&!key(37)&&!key(39)&&
       !key(18)&&!key(1)&&!key(2)&&!key(27)&&focused()){

        down=0;
    }
    // Q shares RB. Only replace the keyboard action in a verified driving context.
    if(button==3&&(key(81)||tauntHeld())&&GetTickCount64()<atomic_load(&sigGate)&&
       !atomic_load(&windowLost)&&!atomic_load(&blockPanelTriggers)&&focused()&&
       !key(69)&&!key(9)&&!key(37)&&!key(39)&&!key(18)&&!key(1)&&!key(2)&&!key(27))
        down=tauntHeld()?0x800u:0;
    unsigned swim=(button==6||button==9||button==3||button==7)?swimActive():0;
    if(swim)down=swimButton(swim,button,down);
    else if(button>=2&&button<=7){
        unsigned c=rideCommand();
        if(c){
            unsigned sprint=6+((c>>8)&1);
            unsigned hop=(c>>13)&7;
            bool brake=brakeDown(c);
            if((button==6||button==7)&&(key(32)||brake))down=0;
            if(button==sprint&&pedalDown(c)&&key(bypassKey))down=button==6?0x4u:0x10u;
            if(!(c&WATER_RIDE)&&!brake&&button==hop&&key(cycleJumpKey))
                down=button==5?0x8u:button==7?0x10u:button==3?0x800u:0x400u;
        }
    }
    if(button==9&&down&&key(17)&&GetTickCount64()<atomic_load(&idleCtrlUntil)&&focused()&&!atomic_load(&windowLost))down=0;
    ((CycleButtonFn)buttonNext)(pad,button,down);
}
