// VISE v1.2.5 core/include/vise/dx12_imgui_overlay.hpp, ViseUiDrawBridge.
// Only the prefix through draw_game_atlas is needed. Never access game
// memory from the overlay callback. Publish copied primitive values only.
#include <stdatomic.h>
typedef int (VISE_CALL *AtlasDraw)(void*,float,float,float,float,float,float,float,float,float,float,float,float);
typedef struct {
    uint32_t size;
    void *ctx;
    void (VISE_CALL *prior[28])(void);
    AtlasDraw draw;
} AtlasBridge;
_Static_assert(offsetof(AtlasBridge,draw)==240,"VISE x64 bridge offset");
static AtlasBridge liveBridge;
#if !defined(TEST) || defined(TEST_BRIDGE)
static bool findAtlasBridge(void){
    HMODULE dll=GetModuleHandleW(L"vise_core.dll");
    typedef int (VISE_CALL *GetBridge)(void*,uint32_t);
    GetBridge get=dll?(GetBridge)GetProcAddress(dll,"vise_core_get_ui_bridge"):NULL;
    union { AtlasBridge prefix; unsigned char bytes[4096]; } storage={0};
    if(!get||!get(&storage,sizeof storage))return false;
    AtlasBridge bridge=storage.prefix;
    if(bridge.size<sizeof bridge||!bridge.draw)return false;
    liveBridge=bridge;
    return true;
}
#endif
typedef struct {
    float x,y,w,height,r,g,b,a,u,v,u1,v1;
} LiveOp;
// Fallback strings are copied with their frame, never borrowed from the game.
typedef struct {float x,y,room,px,shade,alpha;bool center;char str[112];} LiveText;
typedef struct {uint64_t at;unsigned n,labels;LiveOp ops[768];LiveText text[32];} LiveFrame;
static _Atomic uint64_t retryGlyphs;
static LiveFrame liveBuild,liveShared,liveDraw;
static atomic_flag liveLock=ATOMIC_FLAG_INIT;
#include "present.h"
static bool liveMode,preferOverlay;
static void startLive(uint64_t now){
    liveMode=preferOverlay&&presentReady(now);
    liveBuild.labels=liveBuild.n=0;liveBuild.at=now;
}
static float slotFloat(uint64_t slot){
    uint32_t bits=(uint32_t)slot;float value;memcpy(&value,&bits,sizeof value);return value;
}
// The exact same sprite command is used on both runners. Decode normalized
// centre coordinates only at the API boundary. No text remeasurement.
static bool queueSprite(const vise_native_ctx_v1 *call){
    if(liveBuild.n>=sizeof liveBuild.ops/sizeof liveBuild.ops[0])return false;
    const uint64_t *a=call->args;
    float w=slotFloat(a[4]),ht=slotFloat(a[5]);
    liveBuild.ops[liveBuild.n++]=(LiveOp){
        slotFloat(a[2])-w*.5f,slotFloat(a[3])-ht*.5f,w,ht,
        a[7]/255.f,a[8]/255.f,a[9]/255.f,a[10]/255.f,
        slotFloat(a[11]),slotFloat(a[12]),slotFloat(a[13]),slotFloat(a[14])};
    return true;
}
static void queueLabel(const char *s,float x,float y,float room,float px,float shade,float alpha,bool center){
    if(liveBuild.labels>=32)return;
    LiveText *t=&liveBuild.text[liveBuild.labels++];
    *t=(LiveText){x,y,room,px,shade,alpha,center,{0}};
    snprintf(t->str,sizeof t->str,"%s",s);
}
static void liveCopy(LiveFrame *to,const LiveFrame *from){
    to->labels=from->labels;
    if(from->labels)memcpy(to->text,from->text,from->labels*sizeof(LiveText));
    to->at=from->at;to->n=from->n;
    if(from->n)memcpy(to->ops,from->ops,from->n*sizeof(LiveOp));
}
static void finishLive(void){
    if(!preferOverlay||atomic_flag_test_and_set(&liveLock))return;
    liveCopy(&liveShared,&liveBuild);
    atomic_flag_clear(&liveLock);
}
static void drawLive(const vise_draw_api_v1 *d,uint64_t now){
    observePresent(now);
    if(!presentReady(now))return;
    if(!atomic_flag_test_and_set(&liveLock)){
        liveCopy(&liveDraw,&liveShared);
        atomic_flag_clear(&liveLock);
    }
    if((!liveDraw.n&&!liveDraw.labels)||(now>liveDraw.at&&now-liveDraw.at>250))return;
    float sx=d->viewport_width,sy=d->viewport_height;
    for(unsigned j=0;j<liveDraw.n;j++){
        const LiveOp *p=&liveDraw.ops[j];
        float x=p->x*sx,y=p->y*sy,w=p->w*sx,ht=p->height*sy;
        if(p->u==p->u1&&p->v==p->v1){
            // The bridge rejects zero-area UVs. Native samples solid white here.
            d->draw_rect(d->ctx,x,y,w,ht,p->r,p->g,p->b,p->a,0);
        }else if(liveBridge.draw){
            if(!liveBridge.draw(liveBridge.ctx,x,y,w,ht,p->u,p->v,p->u1,p->v1,p->r,p->g,p->b,p->a))
                atomic_store(&retryGlyphs,now+2000);
        }
    }
    if(!liveDraw.labels||!d->measure_text_px||!d->draw_text_px)return;
    sx/=1920.f;sy/=1080.f;
    for(unsigned i=0;i<liveDraw.labels;i++){
        const LiveText *t=&liveDraw.text[i];
        float px=t->px*fminf(sx,sy),w=0,ht=0,x=t->x*sx;
        vise_str_view_t str=view(t->str);
        d->measure_text_px(d->ctx,str,px,1,&w,&ht);
        if(w>t->room*sx&&t->room>0){
            px*=t->room*sx/w;
            d->measure_text_px(d->ctx,str,px,1,&w,&ht);
        }
        if(t->center)x+=(t->room*sx-w)*.5f;
        d->draw_text_px(d->ctx,x,(t->y-2)*sy,str,px,1,t->shade,t->shade,t->shade,t->alpha,VISE_TEXT_ALIGN_LEFT);
    }
}
