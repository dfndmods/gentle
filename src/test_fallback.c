#define TEST_FALLBACK
#include "test_parity.c"
#undef main
static int bars,labels,glyphs;
static bool rejectGlyph;
static void rect(void *ctx,float x,float y,float w,float ht,float r,float g,float b,float a,float radius){
 assert(w>=0&&ht>=0&&a>=0&&a<=1);bars++;
}
static int glyph(void *ctx,float x,float y,float w,float ht,float u,float v,float u1,float v1,float r,float g,float b,float a){
 glyphs++;return !rejectGlyph;
}
static void measure(void *ctx,vise_str_view_t s,float px,int weight,float *w,float *ht){
 *w=s.len*px*.6f;*ht=px;
}
static void label(void *ctx,float x,float y,vise_str_view_t s,float px,int weight,float r,float g,float b,float a,int align){
 assert(isfinite(x)&&isfinite(y)&&px>0&&s.len>0);labels++;
}
int main(void){
 vise_draw_api_v1 d={.viewport_width=2560,.viewport_height=1440,.draw_rect=rect,.measure_text_px=measure,.draw_text_px=label};
 preferOverlay=true;ms=100;
 for(int i=0;i<101;i++){ms+=32;observePresent(ms);}
 feedback=GAS;showPressure=1;
 for(int style=0;style<2;style++)for(int size=50;size<=175;size+=25)for(int kind=1;kind<=9;kind++){
    hudMode=style;scale=size;ms+=40;startLive(ms);
    gauge("GAS 46%   BRAKE 66%",46,kind,.7f,ms);
    assert(plainLabels&&liveBuild.n>=12&&liveBuild.labels);
    bars=labels=0;finishLive();drawLive(&d,ms);
    assert(bars>=12&&labels>0&&!glyphs);
 }
 hudMode=0;scale=100;startLive(ms);hudNotice("GENTLE ON",755,500,ms);
 assert(liveBuild.labels&&liveBuild.n);
 startLive(ms);poolHUD(true,.2f,.1f,true,ms);assert(liveBuild.labels&&liveBuild.n>20);
 vise_gameui_glyph gs[]={{65,1,1,9,18,0,9}};
 vise_gameui_atlas_font font={.face="condensed",.size=24,.cap=20,.glyphs=gs,.glyph_count=1};
 vise_gameui_atlas data={.width=2048,.height=1024,.fonts=&font,.font_count=1};
 face=condensed=&font;atlas=&data;viewHeight=1080;liveBridge.draw=glyph;
 for(int i=0;i<4;i++){
    if(i==3)for(int k=0;k<55;k++){ms+=40;observePresent(ms);}
    ms+=40;startLive(ms);rejectGlyph=i==1;
    gauge("A",50,6,.7f,ms);bars=labels=glyphs=0;finishLive();drawLive(&d,ms);
    assert(bars>0);
    if(i==2)assert(labels&&!glyphs);else assert(!labels&&glyphs);
 }
 puts("PASS 108 missing-font layouts, notices, spin, late font, rejected draw and recovery");
}
