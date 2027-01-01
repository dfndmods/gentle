#include <stdlib.h>
// Compare real Native sprite commands with Classic's overlay callback.
// Synthetic font metrics only. No external game assets or renderer needed.
#define main baseSuite
#include "test.c"
#undef main
#include "live_hud.h"
typedef struct {int bottom;} RECT;
typedef void *HMODULE;
#define GetClientRect(w,r) ((r)->bottom=1080,1)
#define GetModuleHandleW(n) NULL
#define GetProcAddress(m,n) NULL
#define render realRender
#define meterHUD realMeter
#define gymHUD realGym
#include "hud.h"
static void keyLabel(int key,char *b,int n){snprintf(b,n,"KEY");}
static vise_native_ctx_v1 expected[768];
static int count,indexOp;
static float vw,vh;
static vise_status_t record(void *u,uint64_t id,vise_native_ctx_v1 *c){
 assert(count<768);expected[count++]=*c;return VISE_OK;
}
static int match(void *ctx,float x,float y,float w,float height,float u,float v,float u1,float v1,float r,float g,float b,float alpha){
 assert(indexOp<count);
 const uint64_t *a=expected[indexOp++].args;
 assert(fabsf(x+w/2-slotFloat(a[2])*vw)<.001f);
 assert(fabsf(y+height/2-slotFloat(a[3])*vh)<.001f);
 assert(w==slotFloat(a[4])*vw&&height==slotFloat(a[5])*vh);
 assert(r==a[7]/255.f&&g==a[8]/255.f&&b==a[9]/255.f&&alpha==a[10]/255.f);
 if(u>=0)assert(u==slotFloat(a[11])&&v==slotFloat(a[12])&&u1==slotFloat(a[13])&&v1==slotFloat(a[14]));
 else assert(a[11]==a[13]&&a[12]==a[14]);
 return 1;
}
static void shape(void *ctx,float x,float y,float w,float ht,float r,float g,float b,float a,float radius){
 assert(!radius);match(ctx,x,y,w,ht,-1,0,0,0,r,g,b,a);
}
#ifndef TEST_FALLBACK
int main(void){
 vise_host_api_v1 host={.invoke_native=record};h=&host;
 vise_gameui_glyph glyphs[96];
 for(int i=0;i<96;i++)glyphs[i]=(vise_gameui_glyph){32+i,i*12,4,9,22,-1,8+i%6};
 vise_gameui_atlas_font fonts[]={
 {.face="bold",.size=24,.cap=19,.cap_top=2,.glyphs=glyphs,.glyph_count=96},
 {.face="condensed",.size=24,.cap=20,.cap_top=4,.glyphs=glyphs,.glyph_count=96}};
 vise_gameui_atlas_rect white={"white",1,1,4,4};
 vise_gameui_atlas data={.width=2048,.height=1024,.fonts=fonts,.font_count=2,.shapes=&white,.shape_count=1};
 atlas=&data;face=fonts;condensed=fonts+1;viewHeight=1080;liveBridge.draw=match;
 int widths[]={1280,1920,2560,3440,3840},heights[]={720,1080,1440,1440,2160};
 int cases=0,total=0;ms=1000;feedback=GAS;showPressure=1;
 for(int i=0;i<100;i++){ms+=32;observePresent(ms);}
 for(int dim=0;dim<5;dim++)for(int mode=0;mode<2;mode++)for(int z=50;z<=175;z+=25)for(int kind=1;kind<=9;kind++){
   scale=z;hudMode=mode;vw=widths[dim];vh=heights[dim];
   vise_draw_api_v1 d={.viewport_width=vw,.viewport_height=vh,.draw_rect=shape};
   ms+=400;count=indexOp=0;liveMode=false;
   const char *label=kind==2?"GAS 46%   BRAKE 66%":kind==1?"GENTLE SPRINT   75%":"GENTLE   100%";
   gauge(label,46,kind,.7f,ms);assert(count>10);
   preferOverlay=true;observePresent(ms);startLive(ms);assert(liveMode);gauge(label,46,kind,.7f,ms);
   assert(liveBuild.n==count);finishLive();drawLive(&d,ms);assert(count==indexOp);
   total+=count;cases++;
 }
 printf("PASS %d gauge layouts, %d sprite comparisons\n",cases,total);
}
#endif
