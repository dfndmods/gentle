// Deterministic Win32 stand-ins for thread ownership and message lifetimes.
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdatomic.h>
#define CALLBACK
#define TRUE 1
#define FALSE 0
typedef void *HWND,*HHOOK,*HCURSOR,*HRAWINPUT;
typedef intptr_t WPARAM,LPARAM,LRESULT;
typedef unsigned long DWORD;
typedef unsigned UINT;
typedef struct {int x,y;} POINT;
typedef struct {unsigned cbSize,flags;} CURSORINFO;
typedef struct {HWND hwnd;int message;WPARAM wParam;LPARAM lParam;} MSG,CWPRETSTRUCT;
typedef struct {int usUsagePage,usUsage;HWND hwndTarget;} RAWINPUTDEVICE;
typedef struct {int dwType;} RAWINPUTHEADER;
typedef struct {int lLastX,lLastY,usButtonFlags,usFlags,usButtonData;} RAWMOUSE;
typedef struct {RAWINPUTHEADER header;struct {RAWMOUSE mouse;} data;} RAWINPUT;
enum {WM_NULL,WM_KILLFOCUS,WM_ACTIVATEAPP,WM_ACTIVATE,WM_SETCURSOR,WM_LBUTTONDOWN,
 WM_LBUTTONDBLCLK,WM_MOUSEMOVE,WM_RBUTTONDOWN,WM_RBUTTONDBLCLK,WM_MBUTTONDOWN,
 WM_MOUSEWHEEL,WM_INPUT,HC_ACTION,PM_REMOVE,WH_GETMESSAGE,WH_CALLWNDPROCRET};
enum {RI_MOUSE_LEFT_BUTTON_DOWN=1,RI_MOUSE_RIGHT_BUTTON_DOWN=4,RI_MOUSE_MIDDLE_BUTTON_DOWN=16,
 RI_MOUSE_WHEEL=1024,MOUSE_MOVE_ABSOLUTE=1,CURSOR_SHOWING=1,WA_INACTIVE=0,RIM_INPUT=0,RIM_TYPEMOUSE=0};
static int widget,receiver,installs,alive,show=-1,failAt,wheelStep=4;
typedef struct {int x,y;} ScreenPoint;
typedef struct {int left,top,right,bottom;} RECT;
enum {WM_KEYDOWN=500,WM_KEYUP,VK_F6};
static bool clipped=true,enabled=true,ignoreF6;
static int toggles,reads;
#define GetClipCursor(p) (*(p)=clipped?(RECT){1,1,1919,1079}:(RECT){0,0,1920,1080},true)
#define GetClientRect(w,p) (*(p)=(RECT){0,0,1920,1080},true)
#define ClientToScreen(w,p) true
#define GetModuleHandleW(s) enabled
static void SendMessageW(HWND w,int msg,int key,LPARAM l){
    assert(w==&widget&&key==VK_F6);
    if(msg==WM_KEYDOWN){toggles++;if(!ignoreF6)clipped=!clipped;}
}
static uint64_t mockClock=100;
static HWND mockFront=&widget;
static _Atomic bool windowLost,poolCapture;
static _Atomic uint64_t poolStick;
static _Atomic int poolDX,poolDY;
#define GetForegroundWindow() mockFront
#define GetTickCount64() mockClock
#define CallNextHookEx(...) 0
#define GetCursor() NULL
#define LoadCursorW(...) (&widget)
#define GetCursorInfo(p) ((p)->flags=show>=0,true)
#define ShowCursor(on) (show+=(on)?1:-1)
#define SetCursor(x) ((void)0)
#define ClipCursor(p) do{assert((p)==NULL&&mockFront==&widget);clips++;}while(0)
#define LOWORD(n) ((n)&65535)
#define HIWORD(n) ((n)>>16)
#define cancelAim() ((void)0)
#define GET_RAWINPUT_CODE_WPARAM(n) (n)

#define GetRawInputData(h,t,r,s,b) (reads++,*(r)=*(RAWINPUT*)(h),sizeof(RAWINPUT))
#define focused() (mockFront==&widget)

#define GetCursorPos(p) true
#define GetLastError() 1158ul
#define GetGuiResources(...) 0ul
#define note(m) ((void)0)
#define GetCurrentProcessId() 1
#define GetWindowThreadProcessId(w,p) (*(p)=1,(w)==&widget?2:3)
#define GetRegisteredRawInputDevices(d,c,s) ((d)[0]=(RAWINPUTDEVICE){1,2,&receiver},1)
#define SetWindowsHookExW(...) (++installs==failAt?NULL:(alive++,&widget))
#define UnhookWindowsHookEx(h) (--alive)
#define SendNotifyMessageW(w,m,a,b) windowMessage(HC_ACTION,0,(LPARAM)&(MSG){w,m,a,b})

#include "mouse.h"
static int packet(int dx,int dy,int buttons){
    RAWINPUT r={.data.mouse={dx,dy,buttons}};
    MSG m={&receiver,WM_INPUT,0,(LPARAM)&r};
    observe(HC_ACTION,PM_REMOVE,(LPARAM)&m);
    assert(m.message==WM_INPUT&&m.lParam==(LPARAM)&r&&m.hwnd==&receiver);
    assert(r.data.mouse.lLastX==dx&&r.data.mouse.lLastY==dy&&r.data.mouse.usButtonFlags==buttons);
    return m.message;
}
int main(void){
    failAt=2;assert(!startMouse()&&alive==0);
    for(int i=0;i<100;i++)assert(!startMouse()&&installs==2);
    mockClock+=3001;
    for(int i=0;i<10000;i++){
        assert(startMouse());openPointer();assert(show==0&&panelOwnsMouse());
        assert(packet(0,8,0)==WM_INPUT&&packet(0,0,2)==WM_INPUT);
        if(i%2){
            mockFront=NULL;
            MSG lost={&widget,WM_KILLFOCUS};
            windowMessage(HC_ACTION,0,(LPARAM)&lost);
            assert(!panelInput&&windowLost&&show==-1);
            assert(packet(0,9,0)==WM_INPUT);
            windowLost=false;mockFront=&widget;revalidate=true;
        }
        closePointer();endMouse();
        assert(show==-1&&packet(4,6,0)==WM_INPUT&&alive==3&&installs==5);
    }
    assert(toggles==20000&&clipped&&startMouse());
    clipped=false;openPointer();closePointer();assert(!clipped&&toggles==20000);
    clipped=true;enabled=false;openPointer();closePointer();assert(clipped&&toggles==20000);
    enabled=true;openPointer();assert(!clipped);
    int before=reads;
    for(int i=0;i<50000;i++)packet(i,-1,0);
    assert(before==reads&&toggles==20001);
    closePointer();assert(clipped&&toggles==20002);
    ignoreF6=true;openPointer();assert(captureStatus==3);closePointer();
    assert(toggles==20003&&clipped);ignoreF6=false;
    openPointer();assert(captureStatus==2&&!clipped);
    MSG manual={&widget,WM_KEYDOWN,VK_F6,1};clipped=true;
    windowMessage(HC_ACTION,0,(LPARAM)&manual);closePointer();
    assert(toggles==20004&&clipped);
    openPointer();mockClock+=251;assert(packet(0,2,0)==WM_INPUT);closePointer();
    mouseY();motionEnabled=true;
    assert(packet(1,0,0)==WM_INPUT&&packet(0,-90,0)==WM_INPUT&&mouseY()==-90);
    assert(packet(0,1,RI_MOUSE_WHEEL)==WM_INPUT&&packet(0,1,2)==WM_INPUT);
    for(int i=1;i<=50000;i++)assert(packet(i,-1,0)==WM_INPUT);
    assert(mouseY()==-49998);
    motionEnabled=false;assert(packet(0,1,0)==WM_INPUT&&mouseY()==0);
    shutdownMouse();assert(!alive&&show==-1);
    puts("PASS simulated attachment failure, 10000 panel cycles, focus loss, cursor balance and packet release");
}
