#include "pointer.h"
static _Atomic bool motionEnabled;
static _Atomic bool middleEvent,clickEvent;
static _Atomic int wheelRaw,wheelMsg;
static int remainderWheel,wheelNotches;
static bool useRaw;
static int scroll(void){
    int raw=atomic_exchange(&wheelRaw,0),msg=atomic_exchange(&wheelMsg,0);
    static uint64_t rawAt;
    uint64_t now=GetTickCount64();
    if(raw){useRaw=true;rawAt=now;}
    if(useRaw&&now-rawAt>25)useRaw=false;
    remainderWheel+=useRaw?raw:msg;
    int n=remainderWheel/120;remainderWheel%=120;
    wheelNotches=n>50?50:n< -50?-50:n;return wheelNotches*wheelStep;
}
static void flushWheel(void){
    atomic_store(&wheelRaw,0);atomic_store(&wheelMsg,0);remainderWheel=wheelNotches=0;
}
#ifndef TEST
static HHOOK mouseHook;
static _Atomic bool observing;
static void panelMessage(MSG *m){
    if(m->message!=WM_LBUTTONDOWN&&m->message!=WM_LBUTTONDBLCLK&&
       m->message!=WM_RBUTTONDOWN&&m->message!=WM_RBUTTONDBLCLK)return;
    if(m->hwnd!=gameWindow||!panelOwnsMouse())return;
    if(m->message==WM_LBUTTONDOWN)atomic_store(&clickEvent,true);
    // Always deliver releases, even for a press that predates the panel.
    m->message=WM_NULL;m->lParam=0;m->wParam=0;
}
static LRESULT CALLBACK panelMove(int code,WPARAM wp,LPARAM lp){
    if(code==HC_ACTION&&wp==PM_REMOVE&&panelInput)panelMessage((MSG*)lp);
    return CallNextHookEx(NULL,code,wp,lp);
}
static _Atomic int64_t mouseSum;
static _Atomic bool relativeSeen;
static POINT cursor;
static bool cursorOK;
static LRESULT CALLBACK observe(int code, WPARAM removal, LPARAM data){
    if(code==HC_ACTION && removal==PM_REMOVE && observing && !windowLost){
        // During placement pass every message to the runner untouched,
        // including combined move/button packets and wheel input.
        if(!atomic_load(&panelInput)&&
           (atomic_load(&poolStick)&0x0200fc00u)==0x02008000u)
            return CallNextHookEx(NULL,code,removal,data);
        MSG *m=(MSG*)data;
        if(panelInput){
            panelMessage(m);
            return CallNextHookEx(NULL,code,removal,data);
        }
        if(m->message==WM_LBUTTONDOWN)atomic_store(&clickEvent,true);
        if(m->message==WM_MBUTTONDOWN)atomic_store(&middleEvent,true);
        if(m->message==WM_MOUSEWHEEL)atomic_fetch_add(&wheelMsg,(short)HIWORD(m->wParam));
        if(m->message==WM_INPUT){
            RAWINPUT r;
            UINT size=sizeof r;
            if(GetRawInputData((HRAWINPUT)m->lParam,RID_INPUT,&r,&size,sizeof(RAWINPUTHEADER))!=(UINT)-1 &&
               r.header.dwType==RIM_TYPEMOUSE){
                if(r.data.mouse.usButtonFlags&RI_MOUSE_LEFT_BUTTON_DOWN)atomic_store(&clickEvent,true);
                if(r.data.mouse.usButtonFlags&RI_MOUSE_MIDDLE_BUTTON_DOWN)atomic_store(&middleEvent,true);
                if(atomic_load(&poolCapture)&&!atomic_load(&panelInput)&&focused()&&!(r.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
                    atomic_fetch_add(&poolDX,r.data.mouse.lLastX);
                    atomic_fetch_add(&poolDY,r.data.mouse.lLastY);

                }
                RAWMOUSE *rm=&r.data.mouse;
                bool relative=!(rm->usFlags&MOUSE_MOVE_ABSOLUTE);
                if(rm->usButtonFlags&RI_MOUSE_WHEEL)
                    atomic_fetch_add(&wheelRaw,(short)rm->usButtonData);
                if(relative&&motionEnabled){
                    atomic_store(&relativeSeen,true);
                    atomic_fetch_add(&mouseSum,(int64_t)rm->lLastY);
                }

            }
        }
    }
    return CallNextHookEx(NULL,code,removal,data);
}
static DWORD observedThread,windowThread;
static uint64_t retryAt;
static bool revalidate;
static void endMouse(void){
    observing=false;
    relativeSeen=false;mouseSum=0;cursorOK=false;
}
static void shutdownMouse(void){
    closePointer();endMouse();
    if(moveHook)UnhookWindowsHookEx(moveHook);
    if(cursorHook)UnhookWindowsHookEx(cursorHook);
    if(mouseHook)UnhookWindowsHookEx(mouseHook);
    mouseHook=moveHook=cursorHook=NULL;gameWindow=NULL;
}
static void mouseError(DWORD err){
    char buf[128];
    snprintf(buf,sizeof buf,"GK1000: mouse unavailable error=%lu USER=%lu",err,GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS));
    note(buf);
}
static bool startMouse(void){
    if(windowLost)return false;
    HWND front=GetForegroundWindow();
    if(mouseHook&&gameWindow==front&&!revalidate){
        if(!observing){cursorOK=GetCursorPos(&cursor);observing=true;}
        return true;
    }
    uint64_t now=GetTickCount64();
    if(now<retryAt)return false;
    DWORD owner=0,uiThread=GetWindowThreadProcessId(front,&owner);
    if(!uiThread||owner!=GetCurrentProcessId())return false;
    // On success the return value is the number written. The in/out
    // capacity can remain larger. Never scan the unused tail of the array.
    RAWINPUTDEVICE devices[64]={0};
    UINT capacity=64;
    UINT written=GetRegisteredRawInputDevices(devices,&capacity,sizeof devices[0]);
    DWORD thread=uiThread;
    if(written<=64){
        for(UINT i=0;i<written;i++){
            if(devices[i].usUsagePage!=1||devices[i].usUsage!=2||!devices[i].hwndTarget)continue;
            DWORD pid=0,id=GetWindowThreadProcessId(devices[i].hwndTarget,&pid);
            if(id&&pid==owner){thread=id;break;}
        }
    }else if(mouseHook&&gameWindow==front)thread=observedThread;
    revalidate=false;
    if(mouseHook&&(observedThread!=thread||windowThread!=uiThread))shutdownMouse();
    gameWindow=front;
    if(!mouseHook){
        observedThread=thread;windowThread=uiThread;
        mouseHook=SetWindowsHookExW(WH_GETMESSAGE,observe,NULL,thread);
        if(mouseHook)cursorHook=SetWindowsHookExW(WH_CALLWNDPROCRET,windowMessage,NULL,uiThread);
        if(cursorHook&&thread!=uiThread)moveHook=SetWindowsHookExW(WH_GETMESSAGE,panelMove,NULL,uiThread);
        if(!cursorHook||(thread!=uiThread&&!moveHook)){
            DWORD err=GetLastError();shutdownMouse();
            if(!retryAt)mouseError(err);
            retryAt=now+3000;return false;
        }
        note(retryAt?"GK1000: mouse observer restored":"GK1000: mouse observer ready");
        retryAt=0;
    }
    cursorOK=GetCursorPos(&cursor);observing=true;return true;
}
static int64_t mouseY(void){
    if(atomic_load(&relativeSeen))return atomic_exchange(&mouseSum,0);
    POINT next;
    if(!GetCursorPos(&next))return 0;
    int64_t delta=cursorOK?(int64_t)next.y-cursor.y:0;
    cursor=next;cursorOK=true;
    return delta;
}
#else
static bool revalidate;
static int64_t motion;
static bool startMouse(void){motion=0;return true;}
static int64_t mouseY(void){int64_t r=motion;motion=0;return r;}
static void endMouse(void){}
#endif
