#include "game_ui.h"
typedef int (VISE_CALL *get_ui_fn)(void*,uint32_t);
static const vise_gameui_atlas *atlas;
static const vise_gameui_atlas_font *face,*condensed,*titleFace,*panelFace;
static int viewHeight;
static uint64_t sprite;
static vise_gameui_api_v1 ui;
static bool bindGameUI(void){
    if(!ui.game_atlas){
        HMODULE core=GetModuleHandleW(L"vise_core.dll");
        get_ui_fn get=core?(get_ui_fn)GetProcAddress(core,"vise_core_get_gameui_api"):NULL;
        vise_gameui_api_v1 temp={0};
        if(!get||!get(&temp,sizeof temp)||!temp.available||
           temp.size<offsetof(vise_gameui_api_v1,game_atlas)+sizeof temp.game_atlas||!temp.game_atlas){
            
            return false;
        }
        ui=temp;
    }
    return true;
}
#if !defined(TEST) || defined(TEST_BRIDGE)
// VISE reads the archives on the game thread and builds its atlas asynchronously.
// Ask once while the archives are open. No overlay registration or drawing here.
static void primeFonts(uint64_t now){
    static bool requested;
    static uint64_t retry;
    if(!preferOverlay||requested||now<retry)return;
    retry=now+250;
    if(!bindGameUI())return;
    const vise_gameui_atlas *pending=NULL;
    const char *reason=NULL;
    vise_status_t status=ui.game_atlas(ui.ctx,&pending,&reason);
    if(status==VISE_OK){
        requested=true;
    }else if(status==VISE_ERR_NOT_FOUND){
        retry=now+10000;
    }else if(status!=VISE_ERR_UNAVAILABLE){
        requested=true;
    }
}
#endif
static bool ready(uint64_t now){
#if !defined(TEST) || defined(TEST_BRIDGE)
    if(preferOverlay){
        static uint64_t nextBridge;
        if(!liveMode||!presentReady(now))return false;
        if(!liveBridge.draw){
            if(now<nextBridge)return false;
            nextBridge=now+2000;
            if(!findAtlasBridge())return false;
        }
    }
#endif
    static uint64_t retry;

    static bool warned;
    static uint64_t checkSize;
    if(face&&now<checkSize)return true;
    checkSize=now+500;
    RECT bounds;
    int height=GetClientRect(GetForegroundWindow(),&bounds)&&bounds.bottom>0?bounds.bottom:1080;
    if(face&&height==viewHeight)return true;
    if(face)goto selectFont;
    if(now<retry)return false;
    retry=now+500;
    const char *reason=NULL;
    if(!bindGameUI())return false;
    if(!sprite){
        if(!resolve("GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV",&sprite))sprite=0x9F47B86CD5A28148ULL;
    }
    if(ui.game_atlas(ui.ctx,&atlas,&reason)!=VISE_OK||!atlas||!atlas->fonts||!atlas->width||!atlas->height){
        if(!warned){note("GK1000: waiting for game font");if(reason)note(reason);warned=true;}
        return false;
    }
selectFont:
    viewHeight=height;
    int best=100000,heading=100000,title=100000;
    face=condensed=titleFace=panelFace=NULL;int plainBest=100000;
    for(unsigned j=0;j<atlas->font_count;j++){
        const vise_gameui_atlas_font *f=&atlas->fonts[j];
        if(!f->face||!f->glyphs||!f->glyph_count||!f->size)continue;
        int cap=f->cap>0?(int)f->cap:(int)f->size*7/10;
        int style=!strcmp(f->face,"condensed")?0:!strcmp(f->face,"heavy")?1:2;
        int need=(height*19+1079)/1080;
        int big=(height*30+1079)/1080;
        int rank=style*2000+abs(cap-need)+(cap<need?500:0);
        if(style<2&&rank<heading){heading=rank;condensed=f;}
        // Prefer a sharper heavy or bold cut when condensed must be enlarged.
        int weight=style<2?style:!strcmp(f->face,"bold")?2:3;
        int cost=weight*10+abs(cap-big)+(cap<big?(big-cap)*5:0);
        if(cost<title){title=cost;titleFace=f;}
        int target=(height*12+1079)/1080;
        int plainScore=abs(cap-target)+(cap<target?1000:0);
        if(!strcmp(f->face,"plain")&&plainScore<plainBest){plainBest=plainScore;panelFace=f;}
        int score=(!strcmp(f->face,"bold")?0:!strcmp(f->face,"plain")?1000:2000)+abs(cap-need)+(cap<need?500:0);
        if(score<best){best=score;face=f;}
    }
    if(!face)return false;
    if(!condensed)condensed=face;
    if(!titleFace)titleFace=condensed;
    return true;
}
static uint32_t fp(float v){uint32_t raw;memcpy(&raw,&v,4);return raw;}
static float ox,oy;
// Atlas pointers remain valid for the session. Cache the four active faces.
static const vise_gameui_glyph *glyphFor(unsigned char code){
    static const vise_gameui_atlas_font *fonts[4];
    static const vise_gameui_glyph *table[4][256];
    static unsigned replacement;
    for(int i=0;i<4;i++)if(fonts[i]==face)return table[i][code];
    unsigned slot=replacement++%4;
    fonts[slot]=face;memset(table[slot],0,sizeof table[slot]);
    for(unsigned j=0;j<face->glyph_count;j++){
        unsigned c=face->glyphs[j].code;
        if(c<256&&!table[slot][c])table[slot][c]=face->glyphs+j;
    }
    return table[slot][code];
}
static bool drawLine(const char *str,float alpha,float dx,float dy,unsigned rgb){
    float k=(face->cap>0?12.f/face->cap:17.f/face->size)*scale*.01f;
    float x=ox+dx,y=oy+dy-face->cap_top*k;
    for(;*str;str++){
        const vise_gameui_glyph *g=glyphFor((unsigned char)*str);
        if(!g){x+=5*scale*.01f;continue;}
        if(*str!=' '&&g->w&&g->h){
            float w=g->w*k,height=g->h*k,aw=atlas->width,ah=atlas->height;
            vise_native_ctx_v1 call={.size=sizeof call,.arg_count=15,.args={
                atlas->key,atlas->texture_hash,fp((x+g->xoff*k+w*.5f)/1920),fp((y+height*.5f)/1080),
                fp(w/1920),fp(height/1080),0,rgb,rgb,rgb,(unsigned)(alpha*255+.5f),
                fp(g->x/aw),fp(g->y/ah),fp((g->x+g->w)/aw),fp((g->y+g->h)/ah)}};
            if(liveMode){if(!queueSprite(&call))return false;}
            else if(h->invoke_native(h->ctx,sprite,&call)!=VISE_OK)return false;
        }
        x+=g->advance*k+.35f*scale*.01f;
    }
    return true;
}
static bool plainLabels;
static bool gaugeReady(uint64_t now){
    bool available=ready(now);
    plainLabels=liveMode&&(!available||now<atomic_load(&retryGlyphs));
    return available||liveMode;
}
static float gaugeAlpha;
static bool bar(float x,float y,float w,float height,unsigned red,unsigned green,unsigned blue){
    if(liveMode){
        if(liveBuild.n>=768)return false;
        liveBuild.ops[liveBuild.n++]=(LiveOp){
            (x+w*.5f)/1920.f-(w/1920.f)*.5f,(y+height*.5f)/1080.f-(height/1080.f)*.5f,
            w/1920.f,height/1080.f,red/255.f,green/255.f,blue/255.f,(unsigned)(230*gaugeAlpha)/255.f,0,0,0,0};
        return true;
    }
    for(unsigned j=0;atlas->shapes&&j<atlas->shape_count;j++){
        const vise_gameui_atlas_rect *r=&atlas->shapes[j];
        if(!r->name||strcmp(r->name,"white"))continue;
        float u=(r->x+.5f*r->w)/atlas->width,v=(r->y+.5f*r->h)/atlas->height;
        vise_native_ctx_v1 c={.size=sizeof c,.arg_count=15,.args={
            atlas->key,atlas->texture_hash,fp((x+w*.5f)/1920),fp((y+height*.5f)/1080),
            fp(w/1920),fp(height/1080),0,red,green,blue,(unsigned)(230*gaugeAlpha),fp(u),fp(v),fp(u),fp(v)}};
        return h->invoke_native(h->ctx,sprite,&c)==VISE_OK;
    }
    return false;
}
// Match drawLine advances and include the right edge of overhanging glyphs.
static float inkWidth(const char *text){
    float k=(face->cap>0?12.f/face->cap:17.f/face->size)*scale*.01f;
    float pos=0,right=0;
    for(;*text;text++){
        const vise_gameui_glyph *g=glyphFor((unsigned char)*text);
        if(!g){pos+=5*scale*.01f;continue;}
        if(*text!=' ')right=fmaxf(right,pos+(g->xoff+g->w)*k);
        pos+=g->advance*k+.35f*scale*.01f;
    }
    return fmaxf(pos,right);
}
// Non-overlapping strips keep translucent corners at a uniform opacity.
static void panel(float x,float y,float w,float h,float s){
    bar(x,y+5*s,w,h-10*s,12,16,22);
    for(int i=0;i<5;i++){
        float dy=4.5f-i,d=(5-sqrtf(25-dy*dy))*s;
        bar(x+d,y+i*s,w-2*d,s,12,16,22);
        bar(x+d,y+h-(i+1)*s,w-2*d,s,12,16,22);
    }
}
static void fitText(const char *str,float a,float dx,float dy,unsigned rgb,float room){
    if(liveMode&&plainLabels){
        queueLabel(str,ox+dx,oy+dy,room,16.f*scale*.01f,rgb/255.f,a,false);
        return;
    }
    int prev=scale;
    float w=inkWidth(str);
    if(w>room)scale=(int)(scale*room/w);
    drawLine(str,a,dx,dy,rgb);
    scale=prev;
}
static void gauge(const char *text,int pct,int kind,float a,uint64_t now){
    if(!hudEnabled||a<=0||!gaugeReady(now))return;
    if(kind!=4&&kind!=5)gaugeCeiling=hudBottom-hudPitch(kind);
    static uint64_t began[10],seenAt[10];
    if(!seenAt[kind]||now-seenAt[kind]>180)began[kind]=now;
    seenAt[kind]=now;
    float entering=fminf(1,(now-began[kind])/115.f);
    entering=1-(1-entering)*(1-entering);
    a*=.4f+.6f*entering;
    static int lastKind;
    static float shown;
    static uint64_t last;
    bool sprinting=kind==1&&strstr(text,"SPRINT");
    float fill=pct;
    float f=(now-last)/80.f;
    if(lastKind!=kind||f>=1||kind>=4)shown=fill;
    else shown+=(fill-shown)*f;
    last=now;lastKind=kind;
    float s=scale*.01f,width=276*s;
    bool detail=kind==2&&showPressure&&feedback!=RESET;
    float extra=detail?28*s:0;
    float x=ox=hudLeft+13*s-5*s*(1-entering),y=oy=hudBottom-44*s-extra;
    gaugeAlpha=a;
    unsigned red=kind==1?255:kind==3?255:35;
    unsigned green=kind==1?44:kind==3?195:222;
    unsigned blue=kind==1?148:kind==3?58:238;
    if(sprinting){red=86;green=241;blue=176;}
    if(kind==2&&terrain==WATER){red=61;green=146;blue=255;}
    if(kind==2&&terrain==AIR){red=164;green=107;blue=255;}
    if(kind==4){red=255;green=85;blue=163;}
    if(kind==9){red=189;green=246;blue=75;}
    if(kind==8){red=255;green=126;blue=58;}
    if(kind==7){red=86;green=241;blue=176;}
    if(kind==6){red=192;green=157;blue=255;}
    if(hudMode==1){
        static const char *const names[]={"","WALK","DRIVE","STEER","LT","RT","GYM","POOL","CYCLE","KAYAK"};
        char line[64];
        const char *name=kind==1&&strstr(text,"SPRINT")?"SPRINT":kind==7?(golfLive?"GOLF":placing?"PLACE":strokeLocked?"LOCK":spinWasDown?"SPIN":"POOL"):names[kind];
        if(kind==9)snprintf(line,sizeof line,"%s",text);
        else if(kind==2)snprintf(line,sizeof line,"%s %d%%   BRAKE %d%%",terrain==AIR?"FLIGHT":terrain==WATER?"SAIL":"GAS",bypassed?100:gasAt(settings.gas),bypassed?100:settings.brake);
        else snprintf(line,sizeof line,"%s  %d%%%s",name,kind==6?gymLevel:pct,
             (kind==4||kind==5)&&strstr(text,"WHEEL")?"   WHEEL":"");
        oy=hudBottom-29*s;
        panel(x-10*s,oy-7*s,184*s,36*s,s);
        fitText(line,a,0,0,250,164*s);
        bar(x,oy+19*s,164*s,3*s,69,76,82);
        if(shown>0)bar(x,oy+19*s,164*s*shown*.01f,3*s,red,green,blue);
        if(sprinting)bar(x+164*s*.75f,oy+17*s,2*s,7*s,255,255,255);
        return;
    }
    panel(x-13*s,y-13*s,302*s,57*s+extra,s);
    bar(x,y+extra+24*s,width,8*s,69,76,82);
    if(kind==6){
        // Keep the selected speed visible even between reps.
        bar(x,y+extra+24*s,width*gymLevel*.01f,8*s,129,91,208);
        red=192;green=157;blue=255;
    }
    if(shown>.01f)bar(x,y+extra+24*s,width*shown*.01f,8*s,red,green,blue);
    if(sprinting)bar(x+width*.75f,y+extra+22*s,2*s,12*s,255,255,255);
    const char *hint=kind>=4?NULL:kind==3?(lessKey==188&&moreKey==190?",.":NULL):
        (minusKey==189&&plusKey==187?"-=":minusKey==109&&plusKey==107?"-+":NULL);
    if(hint)for(int j=0;j<2;j++){
        float dx=width-(45-25*j)*s;
        char label[2]={hint[j],0};
        bar(x+dx,y-4*s,20*s,20*s,57,63,70);
        if(plainLabels)queueLabel(label,x+dx,y,20*s,16*s,235/255.f,a,true);
        else drawLine(label,a,dx+(20*s-inkWidth(label))*.5f,0,235);
    }
    float room=width-(hint?58*s:kind==7?44*s:0);
    const vise_gameui_atlas_font *body=face;
    int oldScale=scale;
    face=condensed;scale=scale*125/100;
    if(detail){
        fitText(vehicleTitle(),a,0,0,255,room);
        scale=oldScale*120/100;
    }
    fitText(text,a,0,extra,detail?217:255,detail?width:room);
    face=body;scale=oldScale;
}
static void gymHUD(unsigned pct,uint64_t now){
    char label[64];
    gymCaption(label,sizeof label);
    gauge(label,pct,6,opacity*.01f,now);
}
static void keyLabel(int,char*,int);
static void meterHUD(unsigned pct,int lt,const char *role,float alpha,uint64_t now){
    char text[96],label[24],other[24];
    if(!strcmp(role,"WHEEL")){
        keyLabel(resetKey,label,sizeof label);
        snprintf(text,sizeof text,"%s   %u%%    WHEEL    %s SWAP",lt?"LT":"RT",pct,label);
    }else if(!strcmp(role,"KEYS")){
        keyLabel(minusKey,label,sizeof label);keyLabel(plusKey,other,sizeof other);
        snprintf(text,sizeof text,"%s   %u%%    KEYS   %s  %s",lt?"LT":"RT",pct,label,other);
    }else snprintf(text,sizeof text,"GENTLE PRESSURE   %s   %u%%   %s",lt?"LT":"RT",pct,role);
    gauge(text,pct,lt?4:5,opacity*.01f*alpha,now);
}
static void poolHUD(bool spin,float sx,float sy,bool aim,uint64_t now){
    if(!hudEnabled||!gaugeReady(now))return;
    char msg[64];
    if(golfLive){
        if(aim)snprintf(msg,sizeof msg,"GENTLE GOLF    AIM  %d%%",poolAim);
        else snprintf(msg,sizeof msg,"GENTLE GOLF    AIM UNAVAILABLE");
        gauge(msg,aim?poolAim:0,7,opacity*.01f,now);return;
    }
    if(strokeLocked&&poolLive&&aim){
        gauge("GENTLE POOL    AIM LOCKED",poolAim,7,opacity*.01f,now);return;
    }
    if(placing&&!spin&&poolLive){
        snprintf(msg,sizeof msg,"GENTLE POOL    PLACE  %d%%",poolPlace);
        gauge(msg,poolPlace,7,opacity*.01f,now);return;
    }
    snprintf(msg,sizeof msg,"GENTLE POOL    %s  %d%%",spin?"SPIN":aim?"AIM":"PLACEMENT",spin?poolSpin:aim?poolAim:poolPlace);
    gauge(msg,spin?poolSpin:aim?poolAim:poolPlace,7,opacity*.01f,now);
    if(!spin||hudMode==1)return;
    float k=scale*.01f,cx=ox+253*k,cy=oy+7*k;
    for(int i=-12;i<=12;i++){
        float half=sqrtf(156.25f-i*i)*k;
        bar(cx-half,cy+(i-.5f)*k,2*half,k,222,246,237);
    }
    bar(cx+(sx*9-2.5f)*k,cy+(sy*9-2.5f)*k,5*k,5*k,10,99,80);
}
static void hudNotice(const char *text,int bottom,uint64_t remaining,uint64_t now){
    if(!hudEnabled||!remaining||!gaugeReady(now))return;
    float s=scale*.01f;
    gaugeAlpha=opacity*.01f*fminf(1,remaining/280.f);
    ox=hudLeft+13*s;oy=bottom-24*s;
    panel(hudLeft,bottom-35*s,302*s,35*s,s);
    const vise_gameui_atlas_font *saved=face;face=condensed;
    fitText(text,gaugeAlpha,0,0,238,276*s);face=saved;
}
static void render(Input i,uint64_t now){
    char text[64];
    float a=caption(text,sizeof text,i,now);
    int base=hudBottom;
    bool off=offText&&now<offUntil;
    bool offSteer=off&&!strcmp(offText,"GENTLE STEERING OFF");
    if(bypassed&&(!off||offSteer)&&i.vehicle){
        snprintf(text,sizeof text,"BYPASS 100%%   BRAKE 100%%");
        gauge(text,100,2,opacity*.01f,now);
        hudBottom-=hudPitch(2);
    }else if(a>0&&(!off||offSteer)){
        gauge(text,mode==1?(feedback==SPRINT?sprintPct:settings.walk):feedback==BRAKE?settings.brake:driveBar(),mode,a,now);
        hudBottom-=hudPitch(mode);
    }
    if(steering&&steerShown&&now-steerShown<(unsigned)fadeMs){
        snprintf(text,sizeof text,"GENTLE STEERING   %d%%",limit);
        float fade=(fadeMs-(now-steerShown))/350.f;
        gauge(text,limit,3,opacity*.01f*fminf(1,fade),now);
        hudBottom-=hudPitch(3);
    }
    if(off){
        gaugeCeiling=hudBottom-scale*46/100;
        hudNotice(offText,hudBottom,offUntil-now,now);
    }
    hudBottom=base;
}
