enum {TAB_X=638,TAB_Y=326,TAB_STEP=59,TAB_WIDTH=55,TAB_HEIGHT=34};
static int playTerrain;
static int row,drag=-1,capture=-1;
static bool prevKeys[256],menuDown,conflict,discardClick;
static uint64_t confirmUntil,repeatAt,tabConfirm;
static float mx=954,my=392;
static const int tabOrder[TAB_COUNT]={0,1,8,2,3,4,5,10,6,9,7};
static const int tabFields[TAB_COUNT][9]={
 {UI_SIZE,ALPHA,XPOS,BASE,FADE,PREVIEW,BOOT,HUD_STYLE},
 {WALKDEF,SPRINT_PACE,SWIM_MODE,GLOBAL_Z,DEFAULT_ON,WHEEL,STEP,MIDDLE,WALK_ON},
 {STEERDEF,CURVE,TAP,RISE,FALL,INCR,STEER_ON},
 {G_AUTO,G_LEVEL,G_STEP,G_SMOOTH,G_MANUAL,GYM_ON},
 {SPORT_ON,P_AIM,P_FLOOR,P_SPIN,P_PLACE,P_KEYS,P_INV},
 {C_ENABLE,C_SPEED,C_STEP,C_RIDE,C_SPRINT,C_JUMP,C_BRAKE_MODE},
 {IDLE_MODE,IDLE_STAND,IDLE_WALL,IDLE_CAR,IDLE_LEDGE,IDLE_RAIL,IDLE_ORDER,IDLE_PROPS},
 {0},
 {GAS_LO,STOP_LO,GASDEF,ASSIST,WHEEL,STEP,DRIVE_ON,NAV_WHEEL,SIGNALS},
 {PRESS_ON,PRESS_HOLD,PRESS_STEP,G_WHEEL,STEP,MIDDLE},
 {K_ENABLE,K_GEAR,K_SHIFT,K_INTERVAL,C_RIDE}
};
static int pageRows(int tab){
    static const int counts[TAB_COUNT]={8,9,7,6,7,7,8,BINDS,9,6,5};return counts[tab];
}
static int pageField(int tab,int j){return !tab&&!j&&hudMode==1?MIN_SIZE:tabFields[tab][j];}
static int countRows(void){return pageRows(page);}
static int fieldAt(int j){return pageField(page,j);}
static int rowPitch(void){return 39;}
static int keyX(int j){return 638+218*(j/8);}
static int keyY(int j){return 391+rowPitch()*(j%8);}
static bool rangeSetting(int n){return n==GAS_LO||n==STOP_LO;}
// Derive markers from current values, including live changes made outside the panel.
// Capture before paint temporarily borrows the HUD scale for font sizing.
static unsigned changedRows(int tab){
    unsigned bits=0;
    for(int j=0;j<pageRows(tab);j++){
        bool changed;
        if(tab==7)changed=bindValue(j)!=stockKeys[j];
        else{
            int n=pageField(tab,j);
            changed=value(n)!=fields[n].initial||
                (rangeSetting(n)&&value(n+1)!=fields[n+1].initial);
        }
        if(changed)bits|=1u<<j;
    }
    return bits;
}
static int rangeFocus;
static int thumbFor(int n,float x){
    float lo=943+(value(n)-5)*214.f/95,hi=943+(value(n+1)-5)*214.f/95;
    if(lo==hi)return x<lo?0:x>hi?1:lo>=1157?0:1;
    return fabsf(x-hi)<fabsf(x-lo);
}
static void resetOne(int j){
    if(page==7){
        if(bindOK(j,stockKeys[j])){assign(j,stockKeys[j]);conflict=false;}
        else conflict=true;
    }else{
        int n=fieldAt(j);
        if(rangeSetting(n)){setValue(n+1,100,true);rangeFocus=0;}
        setValue(n,fields[n].initial,true);
    }
}
static void resetTab(void){
    if(page==0){setValue(UI_SIZE,100,true);setValue(MIN_SIZE,100,true);}
    if(page==7){for(int j=0;j<BINDS;j++)assign(j,stockKeys[j]);conflict=false;}
    else for(int j=0;j<countRows();j++)resetOne(j);
    drag=-1;tabConfirm=confirmUntil=0;
}
static bool hit(float x,float y,float w,float h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;}
static void resetAll(void){
    int original=terrain;
    for(int j=0;j<VEHICLE_TYPES;j++){
        selectTune(j);gasHigh=brakeHigh=100;gasLow=5;brakeLow=40;
        defaults.gas=50;limit=60;syncBrake(&defaults);syncBrake(&settings);
    }
    selectTune(original);
    gasHigh=brakeHigh=100;
    for(int n=0;n<OPTCOUNT;n++)setValue(n,fields[n].initial,true);
    for(int n=0;n<BINDS;n++)assign(n,stockKeys[n]);
    confirmUntil=0;
}
static void slider(int n){
    const Setting *f=fields+n;
    float v=fminf(1,fmaxf(0,(mx-943)/214.f));
    setValue(n,f->low+(int)lroundf(v*(f->high-f->low)/f->step)*f->step,true);
}
#ifndef TEST
static void keyLabel(int k,char *b,int size){
    if(k==96){snprintf(b,size,"Num 0");return;}
    if(k==MENU_CHORD){snprintf(b,size,"Ctrl+Shift+M");return;}
    if(k==POWER_CHORD){snprintf(b,size,"Ctrl+Shift+G");return;}
    if(!k){snprintf(b,size,"Unbound");return;}
    if(k>=112&&k<=135){snprintf(b,size,"F%d",k-111);return;}
    const char *s=k==32?"Space":k==16?"Shift":k==17?"Ctrl":k==18?"Alt":k==4?"M3":k==5?"M4":k==6?"M5":
        k==188?",":k==190?".":k==191?"/":k==189?"-":k==187?"=":NULL;
    if(s)snprintf(b,size,"%s",s);
    else if(!GetKeyNameTextA(MapVirtualKeyA(k,MAPVK_VK_TO_VSC)<<16,b,size))snprintf(b,size,"VK %d",k);
}
#endif
#if !defined(TEST) || defined(TEST_PANEL)
#include "overlay.h"
#include "help.h"
static void panelBar(float x,float y,float w,float ht,int r,int g,int b){
    if(usingOverlay)pushOp((PanelOp){.x=x,.y=y,.w=w,.h=ht,.r=r,.g=g,.b=b},NULL);
    else bar(x,y,w,ht,r,g,b);
}
#define bar panelBar
static void menuText(const char *t,int x,int y,int sz,int width,int shade){
    if(usingOverlay){pushOp((PanelOp){.x=x,.y=y,.w=width,.size=sz,.r=shade,.g=shade,.b=shade},t);return;}
    scale=sz;fitText(t,1,x,y,shade,width);
}
static void centred(const char *t,int x,int y,int size,int w,int shade){
    if(usingOverlay){pushOp((PanelOp){.x=x+3,.y=y,.w=w-6,.size=size,.center=true,.r=shade,.g=shade,.b=shade},t);return;}
    scale=size;
    float width=inkWidth(t);
    if(width>w-12)scale=(int)(size*(w-12)/width);
    drawLine(t,1,x+(w-inkWidth(t))*.5f,y-scale*.06f,shade);
}
static void accent(int x,int y,int w,int ht,int c){
    if(c==8){bar(x,y,w,ht,189,246,75);return;}
    if(c==7){bar(x,y,w,ht,130,170,255);return;}
    if(c==6){bar(x,y,w,ht,255,126,58);return;}
    if(c==5){bar(x,y,w,ht,86,241,176);return;}
    if(c==4){bar(x,y,w,ht,171,127,255);return;}
    bar(x,y,w,ht,c==0?255:c==2?255:35,c==0?44:c==2?195:222,c==0?148:c==2?58:238);
}
static void resetArrow(int x,int y,bool changed){
    bool hot=hit(x-13,y-14,26,28);
    if(!changed&&!hot)return;
    int shade=changed?255:135;
    int green=changed?(hot?226:193):shade,blue=changed?(hot?156:75):shade;
    if(changed)bar(x+6,y-10,4,4,shade,green,blue);
    if(usingOverlay){
        pushOp((PanelOp){.x=x,.y=y,.size=-1,.r=shade,.g=green,.b=blue},NULL);return;
    }
    // A single atlas glyph and two arrowhead strokes replace 19 sprites.
    int keep=scale;scale=99;
    drawLine("C",1,x-inkWidth("C")*.5f,y-7,shade);
    scale=keep;
    bar(x+1,y+1,6,2,shade,green,blue);
    bar(x+5,y+1,2,6,shade,green,blue);
}
static void paint(uint64_t now){
    beginPanel(now);
    if(!usingOverlay)liveMode=false;
    bool fonts=liveMode||ready(now);
    if(!usingOverlay&&!fonts)return;
    if(discardClick&&!usingOverlay)note("GK1000: panel sprite fallback");
    unsigned changes[TAB_COUNT];
    for(int i=0;i<TAB_COUNT;i++)changes[i]=changedRows(i);
    bool displayChanged=minScale!=100||normalScale!=100;
    int keep=scale,oldHUD=hudEnabled,oldFeedback=feedback;
    hudEnabled=1;feedback=GAS;
    char b[96];
    int kind=page==8?2:page==2?3:page==1?1:previewMode;
    int pct=kind==3?limit:kind==1?settings.walk:driveBar();
    if(kind==2)snprintf(b,sizeof b,"GAS %d%%   BRAKE %d%%",gasAt(settings.gas),settings.brake);
    else snprintf(b,sizeof b,"%s   %d%%",kind==1?"GENTLE WALK":"GENTLE STEERING",pct);
    if(hudMode==2&&page!=0)fonts=false;
    if(fonts&&page==1&&row==1){
        snprintf(b,sizeof b,"GENTLE SPRINT   %d%%",sprintPct);
        gauge(b,sprintPct,1,opacity*.01f,now);
    }
    else if(fonts&&page==9)gauge("RT    50%    WHEEL",50,5,opacity*.01f,now);
    else if(fonts&&page==10){
        snprintf(b,sizeof b,"GENTLE KAYAK   %s",gearNames[kayakGear]);
        gauge(b,(kayakGear+1)*100/4,9,opacity*.01f,now);
    }
    else if(fonts&&page==5){
        snprintf(b,sizeof b,"GENTLE CYCLE   %d%%",cycleSpeed);
        gauge(b,cycleSpeed,8,opacity*.01f,now);
    }
    else if(fonts&&page==4&&row==3){
        snprintf(b,sizeof b,"GENTLE POOL    SPIN  %d%%",poolSpin);
        gauge(b,poolSpin,7,opacity*.01f,now);
    }
    else if(fonts&&page==4)poolHUD(false,0,0,true,now);
    else if(fonts&&page==3){
        gymHUD(gymLevel,now);
    }
    else if(fonts&&(page<6||page==8)&&!(page==1&&row>=1))gauge(b,pct,kind,opacity*.01f,now);
    hudEnabled=oldHUD;feedback=oldFeedback;
    ox=oy=0;gaugeAlpha=1;
    if(usingOverlay)bar(610,237,700,613,13,17,27);
    else panel(610,237,700,613,1.6f);
    const vise_gameui_atlas_font *savedFace=face,*body=panelFace?panelFace:face;
    face=body;
    bool tabChanged=changes[page]||(!page&&displayChanged);
    resetArrow(824,811,tabChanged);menuText(tabConfirm>now?"Reset tab?":"Reset tab",843,804,92,115,tabChanged?232:119);
    bar(640,795,150,32,29,37,49);
    face=condensed;centred(confirmUntil>now?"RESET ALL?":"DEFAULTS",640,811,112,150,245);
    accent(1134,795,146,32,1);centred("DONE",1134,811,112,146,15);face=body;
    const int pips[]={0,1,2,4};
    for(int j=0;j<4;j++)accent(638+j*17,259,13,3,pips[j]);
    face=titleFace;
    menuText("GENTLE",638,275,173,250,255);
    face=body;
    char power[24];keyLabel(powerKey,power,sizeof power);
    snprintf(b,sizeof b,"%s   /   ENABLED",power);
    accent(963,282,5,5,5);menuText(b,978,279,81,152,199);
    face=condensed;
    menuText("v1.1.2-rc1",1146,276,106,78,186);
    if(hit(1244,260,38,38))bar(1244,260,38,38,41,50,63);
    centred("X",1244,280,109,38,235);
    const char *tabs[]={"DISPLAY","MOVE","STEER","GYM","POOL & GOLF","CYCLE","IDLE","KEYS","VEHICLES","PRESSURE","KAYAK"};
    const int colors[]={1,0,2,4,5,6,7,1,1,4,8};
    int tabSize=usingOverlay?87:108;
    scale=tabSize;
    if(!usingOverlay)for(int j=0;j<TAB_COUNT;j++){
        float width=inkWidth(tabs[j]);
        if(width>TAB_WIDTH-9){
            tabSize=(int)(scale*(TAB_WIDTH-9)/width);
            scale=tabSize;
        }
    }
    bar(638,360,644,1,55,65,79);
    for(int slot=0;slot<TAB_COUNT;slot++){
        int j=tabOrder[slot],x=TAB_X+slot*TAB_STEP;
        bool current=page==j,hover=hit(x,TAB_Y,TAB_WIDTH,TAB_HEIGHT);
        int tone=current?53:hover?43:28;
        if(hover&&!current)bar(x,TAB_Y,TAB_WIDTH,TAB_HEIGHT,tone,tone+9,tone+21);
        if(current)accent(x,TAB_Y+TAB_HEIGHT-2,TAB_WIDTH,2,colors[j]);
        if(changes[j]||(!j&&displayChanged))bar(x+TAB_WIDTH-6,TAB_Y+2,5,5,255,193,75);
        centred(tabs[j],x,344,tabSize,TAB_WIDTH,current||hover?255:194);
    }
    if(page==8||page==2){
        const char *labels[]={"LAND","WATER","AIR"};
        for(int j=0;j<3;j++){
            int x=638+106*j;
            if(j==terrain)bar(x,365,102,22,31,45,65);
            centred(labels[j],x,376,90,102,j==terrain?255:172);
        }
        menuText("PgUp / PgDn",1150,370,80,128,165);
    }
    face=body;
    if(page==7){
        const char *names[BINDS]={"Settings",sharedZ?"Assists":"Walk",sharedZ?"Drive (split)":"Drive","RT pressure","LT pressure","Sprint / bypass","Reset","Pressure -","Pressure +","Steering","Steer -","Steer +","Forward","Reverse","Left","Right","Pool","Spin","Bike jump","Bike brake","Plugin power","Indicate left","Indicate right"};
        for(int j=0;j<BINDS;j++){
            int x=keyX(j),y=keyY(j);
            bool selected=row==j;
            if(selected){bar(x,y,208,rowPitch()-5,27,35,48);accent(x,y+6,2,22,colors[page]);}
            menuText(names[j],x+8,y+11,89,94,selected?255:198);
            resetArrow(x+196,y+17,changes[page]&(1u<<j));bar(x+104,y+5,78,24,30,37,50);
            keyLabel(bindValue(j),b,sizeof b);
            menuText(capture==j?"Press key":b,x+108,y+11,85,70,255);
        }
    }else for(int j=0;j<countRows();j++){
        int y=391+rowPitch()*j,n=fieldAt(j),v=n==UI_SIZE?keep:value(n);
        const Setting *f=&fields[n];
        if(row==j){bar(638,y,644,rowPitch()-5,27,35,48);accent(638,y+6,2,22,colors[page]);}
        resetArrow(655,y+17,changes[page]&(1u<<j));menuText(n==SIGNALS&&sigLeft&&sigRight?"Custom indicators":f->title,675,y+11,91,245,225);
        if(rangeSetting(n)){
            int lo=value(n),hi=value(n+1);
            int left=943+(lo-5)*214/95,right=943+(hi-5)*214/95;
            bar(943,y+15,214,3,56,66,82);
            if(right>left)accent(left,y+15,right-left,3,1);
            for(int j=0;j<2;j++){
                int at=(j?right:left)-5;
                if(fieldAt(row)==n&&rangeFocus==j)accent(at,y+8,10,17,1);
                bar(at+2,y+10,6,13,245,250,255);
            }
            if(lo==hi)snprintf(b,sizeof b,"%d%% fixed",lo);
            else snprintf(b,sizeof b,"%d - %d%%",lo,hi);
            menuText(b,1170,y+11,96,109,250);
        }else if(n==K_GEAR||n==SIGNALS||n==NAV_WHEEL||n==PREVIEW||n==CURVE||n==HUD_STYLE||n==C_RIDE||n==C_SPRINT||n==C_JUMP||(n>=IDLE_MODE&&n<GAS_LO)||n==SWIM_MODE||n==C_BRAKE_MODE||f->high==1){
            const char *curves[]={"Linear","Smooth","Ease in","Ease out"};
            const char *modes[]={"","Walk","Drive","Steering"};
            const char *automatic[]={"Standard","Minimal","Hidden"};
            const char *rides[]={"Auto","Bicycle","Kayak","Off"};
            const char *sprints[]={"Auto","A","X"};
            const char *hops[]={"B","X","RB","LB"};
            const char *brakes[]={"LT","RT","Both"};
            const char *swims[]={"Off","LS click","A","Forward only"};
            const char *idleChoices[]={"Off","Hold Ctrl","Hold I"};
            const char *variety[]={"Off","Classic first","Varied"};
            const char *nav[]={"Off","Radio","Radio + shops"};
            const char *launch[]={"Off","On","Resume previous state"};
            const char *choice=n==K_GEAR?gearNames[v]:n==K_SHIFT?(v?"Strafe / Fastest":"Fastest / Strafe"):
               n==DEFAULT_ON?launch[v]:n==NAV_WHEEL?nav[v]:n==IDLE_ORDER?(v?"Shuffle":"In order"):
               (n>=IDLE_STAND&&n<=IDLE_LEDGE)?variety[v]:n==IDLE_MODE?idleChoices[v]:n==SWIM_MODE?swims[v]:n==C_BRAKE_MODE?brakes[v]:n==C_JUMP?hops[v]:n==C_RIDE?rides[v]:n==C_SPRINT?sprints[v]:n==HUD_STYLE?automatic[v]:n==CURVE?curves[v]:n==PREVIEW?modes[v]:v?"On":"Off";
            if(f->high==1&&f->low==0&&!(n>=K_SHIFT&&n<=K_ANALOG)){
                if(v)accent(1208,y+11,34,12,colors[page]);
                else bar(1208,y+11,34,12,63,72,85);
                bar(v?1230:1210,y+12,10,10,v?18:220,v?24:225,v?31:234);
                menuText(choice,1167,y+11,87,36,v?245:171);
                continue;
            }
            menuText("<",956,y+11,100,20,170);centred(choice,983,y+18,92,248,245);menuText(">",1246,y+11,100,20,170);
        }else{
            int fill=(v-f->low)*214/(f->high-f->low);if(fill<0)fill=0;if(fill>214)fill=214;
            bar(943,y+15,214,3,56,66,82);
            if(fill)accent(943,y+15,fill,3,n==SPRINT_PACE?5:colors[page]);
            if(n==SPRINT_PACE)bar(1103,y+10,2,13,255,255,255);
            bar(940+fill,y+10,6,13,245,250,255);
            snprintf(b,sizeof b,"%d%s",v,n==K_INTERVAL||n==PRESS_HOLD||n==FADE||n==TAP||n==RISE||n==FALL?" ms":n==XPOS||n==BASE?"":"%");
            menuText(b,1170,y+11,88,76,246);
        }
    }
    bar(638,741,644,1,55,65,79);
    menuText(conflict?"Key in use or reserved. Choose another key or press Esc.":capture>=0?"Press a key. Esc cancels.":panelHelp(),640,755,84,630,185);
    face=savedFace;
    scale=keep;
    if(usingOverlay)publishPanel();
}
#undef bar
#elif defined(TEST)
static void paint(uint64_t now){}
#endif
#ifndef TEST
static void pointerMove(bool fresh){
    if(!gameWindow||GetForegroundWindow()!=gameWindow)return;
    POINT p;RECT area;
    atomic_store(&panelAt,GetTickCount64());
    if(GetCursorPos(&p)&&ScreenToClient(gameWindow,&p)&&GetClientRect(gameWindow,&area)&&area.right&&area.bottom){
        mx=1920.f*p.x/area.right;my=1080.f*p.y/area.bottom;
    }
}
#else
static void pointerMove(bool fresh){}
#endif
static bool closeGuard;
#ifndef TEST
static bool pendingMenu;
static uint64_t menuDeadline;
#endif
static void finishMenu(void){
    atomic_store(&panelLookUntil,0);
#ifndef TEST
    atomic_store(&panelVisible,false);
    int status=atomic_exchange(&captureStatus,0);
    if(status)note(status==2?"GK1000: panel mouse released by Tequila":
        status==3?"GK1000: panel F6 release unconfirmed":"GK1000: panel no native cursor clip detected");
#endif
    if(gymManual)manualUntil=GetTickCount64()+12000;
    closePointer();closeGuard=true;
    opened=false;drag=capture=-1;conflict=false;tabConfirm=confirmUntil=0;savePanel();selectTune(playTerrain);
    flushWheel();offText=NULL;cancelGesture();clearSteer();
    prevDrive=prevWalk=xWasDown=zWasDown=steerPrev=middleWasDown=true;
    menuDown=menuHeld();focusLost=true;
}
static bool edgeKey(int k){return key(k)&&!prevKeys[k];}
static bool settingsInput(uint64_t now){
    bool down=menuHeld(),fresh=down&&!menuDown;
#ifndef TEST
    if(pendingMenu){
        if(!focused()||now>menuDeadline||disabled)pendingMenu=false;
        else if(!atomic_load(&overlaySeen)){menuDown=down;return false;}
        else{pendingMenu=false;fresh=true;}
    }
#endif
    menuDown=down;
    if(!opened&&!fresh&&!closeGuard)return false;
    if(!opened&&closeGuard&&(!focused()||(!key(1)&&!key(2)&&!key(27)&&!down))){
        closeGuard=false;atomic_store(&blockPanelTriggers,false);return false;
    }
#ifndef TEST
    if(opened&&preferOverlay&&!usingOverlay){finishMenu();return true;}
    if(opened&&(!panelInput||gameWindow!=GetForegroundWindow())){finishMenu();return true;}
#endif
    if(!focused()){if(opened)finishMenu();return true;}
    bool init=!opened&&!closeGuard;
    if(init){
#ifndef TEST
        selectPanelRenderer(now);
        if(!usingOverlay&&(preferOverlay||!ready(now)))return true;
#endif
        if(!ped&&!prepare()){stop("GK1000: unavailable input filter");return true;}
        atomic_store(&blockPanelTriggers,true);
        playTerrain=terrain;opened=true;cancelGesture();clearSteer();flushWheel();offText=NULL;
        controls((Input){0},false,false,false,0);
        ramp.running=false;bypassed=false;mouseOn=startMouse();
        if(!mouseOn){finishMenu();return true;}
        openPointer();
    }
    if(closeGuard)return true;
    if(!init&&capture<0&&(fresh||edgeKey(27))){finishMenu();return true;}

    consumed=true;discardClick=init;
    float beforeX=mx,beforeY=my;
    if(panelInput)atomic_store(&panelLookUntil,now+200);
    pointerMove(init);
    bool shortClick=atomic_exchange(&clickEvent,false);
#ifndef TEST
    if(usingOverlay&&displayedSession!=panelSession)discardClick=true;
#endif
    bool click=!init&&!prevKeys[1]&&(key(1)||shortClick),moved=mx!=beforeX||my!=beforeY;
    if(!key(1))drag=-1;
    if(capture>=0){
        if(edgeKey(27)){capture=-1;conflict=false;}
        else for(int k=3;k<=254;k++){
            if(k>=160&&k<=165)continue;
            if(!edgeKey(k))continue;
            if((capture==POWER_BIND||capture==UI_MENU)&&(k==16||k==17))continue;
            if(capture==UI_MENU&&k=='M'&&key(16)&&key(17)){
                menuKey=MENU_CHORD;menuDown=true;capture=-1;conflict=false;break;
            }
            if(capture==POWER_BIND&&k=='G'&&key(16)&&key(17)){
                assign(POWER_BIND,POWER_CHORD);powerWasDown=true;capture=-1;conflict=false;break;
            }
            if(bindOK(capture,k)){assign(capture,k);if(capture==POWER_BIND)powerWasDown=true;capture=-1;conflict=false;menuDown=menuHeld();}
            else conflict=true;
            break;
        }
    }else if(!discardClick){
        if(click&&(hit(1244,260,38,38)||hit(1134,790,146,42))){finishMenu();return true;}
        if(click&&!hit(640,790,150,42))confirmUntil=0;
        if(click&&!hit(810,790,149,42))tabConfirm=0;
        if(click&&hit(640,790,150,42)){
            tabConfirm=0;if(confirmUntil>now)resetAll();else confirmUntil=now+2500;
        }
        if(click&&hit(810,790,149,42)&&(changedRows(page)||(!page&&(minScale!=100||normalScale!=100)))){
            confirmUntil=0;
            if(tabConfirm>now){resetTab();tabConfirm=0;}else tabConfirm=now+2500;
        }
        int tab=page;
        if(edgeKey(9))for(int j=0;j<TAB_COUNT;j++)if(page==tabOrder[j]){tab=tabOrder[(j+1)%TAB_COUNT];break;}
        for(int j=0;j<TAB_COUNT;j++)if(click&&hit(TAB_X+j*TAB_STEP,TAB_Y,TAB_WIDTH,TAB_HEIGHT))tab=tabOrder[j];
        if(page==8||page==2){
            int selected=terrain;
            if(edgeKey(33))selected=(terrain+2)%3;
            if(edgeKey(34))selected=(terrain+1)%3;
            for(int j=0;j<3;j++)if(click&&hit(638+106*j,363,102,26))selected=j;
            if(selected!=terrain){
                drag=-1;rangeFocus=0;tabConfirm=confirmUntil=0;selectTune(selected);
            }
        }
        if(page!=tab){page=tab;row=0;drag=-1;tabConfirm=confirmUntil=0;}
        int len=countRows();
        if(edgeKey(38))row=(row+len-1)%len;
        if(edgeKey(40))row=(row+1)%len;
        if(page==7){
            int dir=edgeKey(37)?-8:edgeKey(39)?8:0;
            if(dir){row=(row+dir+24)%24;if(row>=BINDS)row=(row+dir+24)%24;}
            for(int j=0;j<BINDS;j++)if((moved||click)&&hit(keyX(j),keyY(j),208,rowPitch()-5)){
                row=j;if(click){if(mx>=keyX(j)+184){if(changedRows(page)&(1u<<j))resetOne(j);}else capture=j;}
            }
            if(edgeKey(13))capture=row;
        }else{
            for(int j=0;j<len;j++)if(drag<0&&(moved||click)&&hit(633,391+rowPitch()*j,654,rowPitch()-5))row=j;
            if(click&&hit(640,391+rowPitch()*row,30,rowPitch()-5)&&(changedRows(page)&(1u<<row)))resetOne(row);
            int n=fieldAt(row);
            const Setting *f=&fields[n];
            bool cycle=n==K_GEAR||n==SIGNALS||n==NAV_WHEEL||n==PREVIEW||n==CURVE||n==HUD_STYLE||n==C_RIDE||n==C_SPRINT||n==C_JUMP||(n>=IDLE_MODE&&n<GAS_LO)||n==SWIM_MODE||n==C_BRAKE_MODE||f->high==1;
            int delta=0;
            if(click&&hit(933,391+rowPitch()*row,350,rowPitch()-5)){
                if(rangeSetting(n)){
                    rangeFocus=thumbFor(n,mx);drag=n+rangeFocus;
                }else if(cycle)delta=mx<1002?-1:1;else drag=n;
            }
            if(drag>=0)slider(drag);
            if(edgeKey(37)||edgeKey(39)){delta=key(39)?1:-1;repeatAt=now+300;}
            else if(!cycle&&(key(37)||key(39))&&now>=repeatAt){delta=key(39)?1:-1;repeatAt=now+45;}
            if(rangeSetting(n)){
                if(edgeKey(13))rangeFocus^=1;
                n+=rangeFocus;
            }else if(cycle&&edgeKey(13))delta=1;
            if(delta){
                int v=value(n)+delta*f->step;
                if(cycle)v=v>f->high?f->low:v<f->low?f->high:v;
                setValue(n,v,true);
            }
        }
    }
    // Only key capture needs a full keyboard snapshot. Seed it on entry.
    if(capture>=0){
        for(int k=1;k<255;k++)prevKeys[k]=key(k);
    }else{
        static const int watch[]={1,9,13,27,37,38,39,40};
        for(unsigned i=0;i<sizeof watch/sizeof *watch;i++)prevKeys[watch[i]]=key(watch[i]);
    }
    paint(now);return true;
}
