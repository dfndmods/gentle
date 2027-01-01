// Render every selectable row through the actual menu layout and VISE callback.
// Stub out game font and native drawing. Neither is needed to draw the panel.
#define TEST_PANEL
typedef struct {int unused;} vise_gameui_atlas_font;
static const vise_gameui_atlas_font *face,*panelFace,*titleFace,*condensed;
static float gaugeAlpha,ox,oy;
static void bar(float x,float y,float w,float h,int r,int g,int b){}
#define ready(...) 0
static int previewCalls;
#define gauge(...) ((void)previewCalls++)
#define panel(...) ((void)0)
#define inkWidth(...) 1.f
#define drawLine(...) ((void)0)
#define fitText(...) ((void)0)
#define poolHUD(...) ((void)0)
#define keyLabel(k,b,s) snprintf(b,s,"%s","Ctrl+Shift+G")
#define main regressionSuite
#include "test.c"
#undef main
static int footer,drawn,measured;static bool cold;
static float vw,vh;
static void rect(void *u,float x,float y,float w,float h,float r,float g,float b,float a,float round){
 assert(x>=0&&x+w<=vw&&y>=0&&y+h<=vh);drawn++;
}
static void measure(void*u,vise_str_view_t s,float size,int weight,float*w,float*h){
 measured++;if(cold){*w=*h=0;return;}
 *w=strlen(s.data)*size*.57f;*h=size;
}
static void label(void *u,float x,float y,vise_str_view_t s,float size,int weight,float r,float g,float b,float a,int align){
 float w,h;measure(u,s,size,weight,&w,&h);
 assert(x>=0&&x+w<=vw&&y>=0&&y+h<=vh);
 if(!strcmp(s.data,"DEFAULTS")||!strcmp(s.data,"Reset tab")||!strcmp(s.data,"DONE"))footer++;
 drawn++;
}
int main(void){
 vise_host_api_v1 host={.log=say};h=&host;ms=1000;
 vise_draw_api_v1 d={.size=sizeof d,.draw_rect=rect,.draw_text_px=label,.measure_text_px=measure};
 d.viewport_width=vw=1920;d.viewport_height=vh=1080;
 preferOverlay=true;overlayDraw(NULL,&d);startLive(ms);assert(!liveMode);
 for(int frame=0;frame<100;frame++){ms+=32;overlayDraw(NULL,&d);}
 startLive(ms);assert(liveMode);
 liveBuild.ops[liveBuild.n++]=(LiveOp){.x=.1f,.y=.4f,.w=.2f,.height=.1f,.a=1};
 liveBuild.ops[liveBuild.n++]=liveBuild.ops[0];
 finishLive();overlayDraw(NULL,&d);assert(drawn==2);
 ms+=251;overlayDraw(NULL,&d);assert(drawn==2);
 preferOverlay=false;startLive(ms);assert(!liveMode);finishLive();
 registeredOverlay=true;preferOverlay=true;startLive(ms);assert(liveMode);selectPanelRenderer(ms);page=0;previewCalls=0;paint(ms);assert(previewCalls);preferOverlay=false;liveMode=false;
 registeredOverlay=true;int count=0,maxOps=0;
 int widths[]={1280,1920,2560,3440,3840},heights[]={720,1080,1440,1440,2160};
 for(int k=0;k<5;k++){
    panelVisible=false;d.viewport_width=vw=widths[k];d.viewport_height=vh=heights[k];overlayDraw(NULL,&d);
    selectPanelRenderer(ms);page=row=0;paint(ms);
    drawn=measured=0;cold=true;overlayDraw(NULL,&d);assert(!drawn&&measured);
    cold=false;overlayDraw(NULL,&d);assert(!drawn);
    overlayDraw(NULL,&d);assert(drawn==staging.count&&displayedSession==panelSession);
    panelVisible=false;selectPanelRenderer(ms);paint(ms);drawn=0;
    atomic_flag_test_and_set(&panelLock);overlayDraw(NULL,&d);assert(!drawn);atomic_flag_clear(&panelLock);
    overlayDraw(NULL,&d);assert(drawn==staging.count);
    for(page=0;page<TAB_COUNT;page++)for(row=0;row<countRows();row++){
        assert(panelHelp()&&*panelHelp());footer=drawn=0;paint(ms);overlayDraw(NULL,&d);
        assert(footer==3&&drawn==staging.count&&drawn<256);
        int highlights=0;
        for(unsigned j=0;j<staging.count;j++){
            PanelOp op=staging.items[j];
            if(op.size==0&&op.r==27&&op.g==35&&op.b==48){
                assert(op.h==34&&op.y==391+39*(page==7?row%8:row));highlights++;
            }
        }
        assert(highlights==1);
        if(drawn>maxOps)maxOps=drawn;
        count++;
    }
 }
 ms+=900;beginPanel(ms);assert(!usingOverlay&&!panelVisible);
 overlayDraw(NULL,&d);beginPanel(ms);assert(!usingOverlay);
 selectPanelRenderer(ms);assert(usingOverlay);
 wchar_t names[OPTCOUNT][24]={0};
 for(int n=0;n<OPTCOUNT;n++)if(!retired(n)){
    optionKey(names[n],n);assert(*names[n]&&wcslen(names[n])<24);
    for(int j=0;j<n;j++)assert(wcscmp(names[n],names[j]));
 }
 assert(!wcscmp(names[PRESS_STEP],L"PressureWheelStep"));
 page=row=0;resetAll();setValue(UI_SIZE,175,true);setValue(HUD_STYLE,1,true);
 assert(scale==100&&fieldAt(0)==MIN_SIZE&&hudEnabled);
 setValue(MIN_SIZE,50,true);assert(scale==50&&hudPitch(4)==22);
 setValue(HUD_STYLE,2,true);paint(ms);assert(!hudEnabled&&scale==175);
 setValue(UI_SIZE,120,true);setValue(HUD_STYLE,1,true);assert(scale==50);
 setValue(HUD_STYLE,0,true);assert(scale==120);resetTab();
 assert(scale==100&&minScale==100&&hudEnabled);
 resetAll();for(int i=0;i<TAB_COUNT;i++)assert(!changedRows(i));
 page=8;setValue(GAS_HI,77,true);setValue(STOP_LO,51,true);
 assert(changedRows(8)==3);paint(ms);int gold=0;
 for(unsigned i=0;i<staging.count;i++){
    PanelOp op=staging.items[i];
    if(op.size==-1&&op.r==255&&op.g==193&&op.b==75)gold++;
 }
 assert(gold==3);resetOne(0);assert(changedRows(8)==2);resetTab();assert(!changedRows(8));
 page=7;assign(POOL_BIND,'J');assert(changedRows(7)==(1u<<POOL_BIND));resetTab();assert(!changedRows(7));
 setValue(WHEEL,7,true);assert(changedRows(1)&&changedRows(8));page=1;resetTab();assert(!changedRows(8));
 setValue(UI_SIZE,115,true);page=0;paint(ms);assert(changedRows(0)==1);resetTab();assert(!changedRows(0));
 setValue(SIGNALS,0,true);assert(changedRows(8)==256);resetAll();assert(!changedRows(8));
 page=9;assert(pageField(9,2)==PRESS_STEP);setValue(PRESS_STEP,11,true);assert(pressureStep==11&&changedRows(9)==4);
 resetTab();assert(pressureStep==5&&wheelOnly&&!changedRows(9));
 puts("PASS modified rows, gold markers, tab resets, shared settings, bindings and dual sliders");
 printf("PASS %d panel layouts, max %d operations\n",count,maxOps);
}
