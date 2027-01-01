#include <stdlib.h>
#define main oldTests
#include "test.c"
#undef main
#define TEST_BRIDGE
typedef struct {int bottom;} RECT;
typedef void *HMODULE;
#define GetClientRect(w,r) ((r)->bottom=1080,1)
#define GetModuleHandleW(n) ((HMODULE)1)
static int lookups,attempts;
static int fetch(void*,uint32_t);
static int fetchUI(void*,uint32_t);
static bool provideUI;
#define GetProcAddress(m,n) (lookups++,!strcmp(n,"vise_core_get_ui_bridge")?fetch:(provideUI?fetchUI:NULL))
#include "live_hud.h"
#define render realRender
#define meterHUD realMeter
#define gymHUD realGym
#include "hud.h"
static void keyLabel(int key,char *b,int n){snprintf(b,n,"KEY");}
static int forbidden(void *ctx,float x,float y,float w,float ht,float u,float v,float u1,float v1,float r,float g,float b,float a){
 assert(0);return 0;
}
static int fetch(void *buf,uint32_t bytes){
 assert(bytes>=sizeof(AtlasBridge));AtlasBridge *b=buf;
 attempts++;b->size=attempts==1?offsetof(AtlasBridge,draw):sizeof(*b);
 b->draw=attempts==2?NULL:forbidden;return 1;
}
static int callsAtlas;
static vise_status_t acquire(void *ctx,const vise_gameui_atlas **out,const char **reason){
 static vise_gameui_glyph glyph={65,2,3,4,5,1,4};
 static vise_gameui_atlas_font font={.face="condensed",.size=20,.cap=16,.glyph_count=1,.glyphs=&glyph};
 static vise_gameui_atlas data={.width=2048,.height=1024,.fonts=&font,.font_count=1};
 if(!callsAtlas++){
    assert(ms==100);*out=NULL;*reason="building";return VISE_OK;
 }
 assert(ms>=8100);*out=&data;return VISE_OK;
}
static int fetchUI(void *buf,uint32_t size){
 assert(size==sizeof(vise_gameui_api_v1));
 *(vise_gameui_api_v1*)buf=(vise_gameui_api_v1){.size=size,.available=1,.game_atlas=acquire};
 return 1;
}
int main(int argc,char **argv){
 vise_host_api_v1 host={.log=say};h=&host;preferOverlay=true;
 if(argc>1){
   provideUI=true;ms=100;preferOverlay=false;primeFonts(ms);assert(!lookups);
   preferOverlay=true;
   for(;ms<5100;ms+=10){primeFonts(ms);assert(callsAtlas==1&&!attempts&&!liveBridge.draw);}
   assert(lookups==1);attempts=2;host.resolve_native_name=lookup;
   for(;ms<8100;ms+=10){observePresent(ms);startLive(ms);assert(!ready(ms));}
   observePresent(ms);startLive(ms);assert(ready(ms));
   assert(attempts==3&&callsAtlas==2&&face&&condensed==face);
   puts("PASS early archive request before input, late overlay and font availability");
   return 0;
 }
 for(ms=100;ms<5100;ms+=10){startLive(ms);assert(!ready(ms));}
 for(;ms<8100;ms+=10){observePresent(ms);startLive(ms);assert(!ready(ms));}
 assert(!lookups&&!attempts);
 for(;ms<12100;ms+=10){observePresent(ms);startLive(ms);assert(!ready(ms));}
 assert(attempts==2&&lookups==2&&!liveBridge.draw);
 observePresent(ms);startLive(ms);assert(!ready(ms));
 assert(attempts==3&&lookups==4&&liveBridge.draw);
 ms+=501;startLive(ms);assert(!liveMode&&!ready(ms)&&lookups==4);
 puts("PASS deferred bridge, short table, missing callback, missing game UI, lost overlay");
}
