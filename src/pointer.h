// Keep UI work on the window thread. Losing focus revokes all filtering
// immediately, even when the game thread is suspended.
static _Atomic bool panelInput;
#ifndef TEST
#include "capture.h"
static HHOOK cursorHook,moveHook;
static _Atomic(HWND) gameWindow;
static _Atomic uint64_t panelAt;
static bool panelOwnsMouse(void){
    return panelInput&&!windowLost&&GetTickCount64()-panelAt<250&&GetForegroundWindow()==gameWindow;
}
static int cursorAdds;
static HCURSOR previousCursor,arrow;
static bool cursorActive;
static void applyPointer(bool visible){
    if(visible){
        if(!cursorActive){
            previousCursor=GetCursor();
            arrow=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));
            cursorActive=true;
            releaseRunnerMouse(gameWindow);
        }
        CURSORINFO ci={.cbSize=sizeof ci};
        if(cursorAdds<16&&GetCursorInfo(&ci)&&!(ci.flags&CURSOR_SHOWING)){
            do{cursorAdds++;}while(ShowCursor(TRUE)<0&&cursorAdds<16);
        }
        if(arrow)SetCursor(arrow);
    }else if(cursorActive){
        restoreRunnerMouse(gameWindow);
        while(cursorAdds>0){ShowCursor(FALSE);cursorAdds--;}
        if(!windowLost&&GetForegroundWindow()==gameWindow)SetCursor(previousCursor);
        cursorActive=false;
    }
}
static LRESULT CALLBACK windowMessage(int code,WPARAM wp,LPARAM lp){
    if(code==HC_ACTION){
        const CWPRETSTRUCT *m=(const CWPRETSTRUCT*)lp;
        if(m->hwnd==gameWindow){
            if(m->message==WM_KEYDOWN&&m->wParam==VK_F6&&!sendingCapture&&!(m->lParam&(1L<<30)))
                releasedByPanel=false; // user took over
            if(m->message==WM_KILLFOCUS||(m->message==WM_ACTIVATEAPP&&!m->wParam)||
               (m->message==WM_ACTIVATE&&LOWORD(m->wParam)==WA_INACTIVE)){
                windowLost=true;panelInput=false;
                poolCapture=false;poolStick=0;cancelAim();
                applyPointer(false);
            }else if(m->message==WM_NULL||m->message==WM_SETCURSOR){
                if(!panelInput||panelOwnsMouse())applyPointer(panelInput);
            }
        }
    }
    return CallNextHookEx(NULL,code,wp,lp);
}
static void syncPointer(void){
    if(cursorHook&&gameWindow)SendNotifyMessageW(gameWindow,WM_NULL,0,0);
}
static void openPointer(void){
    if(!cursorHook||windowLost||!gameWindow||GetForegroundWindow()!=gameWindow)return;
    panelAt=GetTickCount64();panelInput=true;syncPointer();
}
static void closePointer(void){
    if(atomic_exchange(&panelInput,false))syncPointer();
}
#else
static void openPointer(void){atomic_store(&panelInput,true);}
static void closePointer(void){atomic_store(&panelInput,false);}
#endif
