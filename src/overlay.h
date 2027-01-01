// The game thread owns all input, layout and natives. Publish only copied
// UTF-8 text and rectangles. The render thread never dereferences game data.
#include <stdatomic.h>
typedef struct {
    float x,y,w,h;
    int r,g,b,size;
    bool center;
    char text[128];
} PanelOp;
typedef struct { unsigned session,count; PanelOp items[256]; } PanelList;
static PanelList staging,sharedPanel,renderPanel;
static atomic_flag panelLock=ATOMIC_FLAG_INIT;
static _Atomic bool panelVisible;
static _Atomic unsigned displayedSession;
static _Atomic unsigned panelSession;
static uint64_t sessionStart;

static float primedWidth,primedHeight;
static bool primeDone;
static _Atomic uint64_t overlaySeen;
static bool usingOverlay,registeredOverlay;
static vise_handle_t overlayHandle;
static void pushOp(PanelOp op,const char *text){
    if(staging.count>=sizeof staging.items/sizeof *staging.items)return;
    if(text)snprintf(op.text,sizeof op.text,"%s",text);
    staging.items[staging.count++]=op;
}
static void copyPanel(PanelList *dst,const PanelList *src){
    dst->session=src->session;dst->count=src->count;
    memcpy(dst->items,src->items,src->count*sizeof(PanelOp));
}
static void publishPanel(void){
    if(!staging.count||atomic_flag_test_and_set(&panelLock))return;
    copyPanel(&sharedPanel,&staging);
    atomic_flag_clear(&panelLock);
    atomic_store(&panelVisible,true);
}
static void VISE_CALL overlayDraw(void *unused,const vise_draw_api_v1 *d){
    (void)unused;
    if(!d||d->size<offsetof(vise_draw_api_v1,measure_text_px)+sizeof d->measure_text_px||
       !d->draw_text_px||!d->measure_text_px||!d->draw_rect||
       !(d->viewport_width>0&&d->viewport_height>0))return;
    uint64_t now=GetTickCount64();
    atomic_store(&overlaySeen,now);
    drawLive(d,now);
    if(!atomic_load(&panelVisible))return;
    bool acquired=!atomic_flag_test_and_set(&panelLock);
    if(acquired){
        copyPanel(&renderPanel,&sharedPanel);
        atomic_flag_clear(&panelLock);
    }
    // Do not replay a stale layout from a previous open on lock contention.
    if(!renderPanel.count||renderPanel.session!=panelSession)return;
    bool prime=!primeDone||primedWidth!=d->viewport_width||primedHeight!=d->viewport_height;
    float sx=d->viewport_width/1920.f,sy=d->viewport_height/1080.f,k=fminf(sx,sy);
    void *ctx=d->ctx;
    for(unsigned i=0;i<renderPanel.count;i++){
        const PanelOp *o=renderPanel.items+i;
        // Resolve the actual sizes and weights before submitting any visible
        // rectangles. Give the host one presentation to upload new glyphs.
        if(prime&&o->size<=0)continue;
        float x=o->x*sx,y=o->y*sy,w=o->w*sx,ht=o->h*sy;
        float r=o->r/255.f,g=o->g/255.f,b=o->b/255.f;
        if(o->size<0){
            if(d->draw_line){
                // Draw a circular reset arrow even on fonts without U+21BA.
                static const float path[][2]={{-5,-2},{-3,-4},{0,-5},{3,-4},{5,-1},{5,2},{3,4},{0,5},{-3,4},{-5,2}};
                float t=fmaxf(1,1.4f*k);
                for(unsigned j=1;j<sizeof path/sizeof *path;j++)
                    d->draw_line(ctx,x+k*path[j-1][0],y+k*path[j-1][1],x+k*path[j][0],y+k*path[j][1],r,g,b,1,t);
                d->draw_line(ctx,x-5*k,y-2*k,x-5*k,y-6*k,r,g,b,1,t);
                d->draw_line(ctx,x-5*k,y-2*k,x-k,y-2*k,r,g,b,1,t);
            }else d->draw_text_px(ctx,x-4*k,y-7*k,view("R"),13*k,1,r,g,b,1,0);
        }else if(!o->size){
            float radius=i?fminf(3*k,fminf(w,ht)*.45f):10*k;
            d->draw_rect(ctx,x,y,w,ht,r,g,b,i?1:.954f,radius);
        }else{
            vise_str_view_t str=view(o->text);
            int weight=o->size>=145?2:o->center||o->size>=100?1:0;
            float px=roundf(o->size*.161f*k),tw=0,th=0;
            d->measure_text_px(ctx,str,px,weight,&tw,&th);
            if(tw>w&&w>0){
                px=fmaxf(1,floorf(px*w/tw));
                d->measure_text_px(ctx,str,px,weight,&tw,&th);
            }
            if(prime){
                if(!isfinite(tw)||!isfinite(th)||tw<0||th<0)return;
                if(o->text[0]&&(!(th>0)||!(tw>0)))return;
                continue;
            }
            if(o->center)x+=(w-tw)*.5f;
            else y+=o->size*.06f*sy;
            d->draw_text_px(ctx,x,y-th*.5f,str,px,weight,r,g,b,1,VISE_TEXT_ALIGN_LEFT);
        }
    }
    if(prime){
        primedWidth=d->viewport_width;primedHeight=d->viewport_height;primeDone=true;
    }else displayedSession=renderPanel.session;
}
static void setupOverlay(void){
    if(h->size>=offsetof(vise_host_api_v1,unregister_hud)+sizeof h->unregister_hud&&
       h->register_hud&&h->unregister_hud)
        registeredOverlay=h->register_hud(h->ctx,overlayDraw,NULL,&overlayHandle)==VISE_OK;
}
static void stopOverlay(void){
    atomic_store(&panelVisible,false);
    if(registeredOverlay)h->unregister_hud(h->ctx,overlayHandle);
    registeredOverlay=false;
}
static void selectPanelRenderer(uint64_t now){
    panelVisible=false;
    ++panelSession;sessionStart=now;
    uint64_t stamp=atomic_load(&overlaySeen);
    bool available=registeredOverlay&&stamp&&(stamp>=now||now-stamp<500);
    if(available!=usingOverlay)note(available?"GK1000: panel VISE overlay":"GK1000: panel sprite fallback");
    usingOverlay=available;
}
static void beginPanel(uint64_t now){
    if(!panelSession)selectPanelRenderer(now);
    // Recover once if VISE stops presenting. Never alternate renderers.
    if(usingOverlay&&now>sessionStart+750){
        uint64_t last=overlaySeen;
        if((now>last&&now-last>750)||displayedSession!=panelSession){
            usingOverlay=false;
            note("GK1000: settings overlay unavailable, using sprites until close");
        }
    }
    staging.session=panelSession;staging.count=0;
    if(!usingOverlay)atomic_store(&panelVisible,false);
}
