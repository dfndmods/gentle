// Read-only UI observations for the exact VISE image matched by prepare().
// Layout reference: skuza-oss/vodka crates/larp-hle/src/mouselook.rs.
// Never invoke a game pointer or cache references to a HUD object between ticks.
static uint64_t imageBase;
static bool guard=true,suspended;
static unsigned clearTicks;
enum Screen { WORLD,SHOP,MODAL,PAUSED,UNKNOWN };
#ifndef TEST
static bool snapshot(uint64_t addr,void *dest,size_t bytes){
    if(addr<65536 || addr>0x7fffffffffffULL-bytes)return false;
    SIZE_T copied=0;
    return ReadProcessMemory(GetCurrentProcess(),(const void*)(uintptr_t)addr,dest,bytes,&copied)&&copied==bytes;
}
#endif
typedef struct {uint32_t name,pad;uint64_t ptr;} Entry;
typedef struct {uint64_t entries;uint16_t count;} Table;
static int visible(const Entry *list,unsigned count,uint32_t name){
    unsigned lo=0,hi=count;
    while(lo<hi){
        unsigned m=lo+(hi-lo)/2;
        if(list[m].name<name)lo=m+1;else hi=m;
    }
    if(lo==count||list[lo].name!=name)return -1;
    uint8_t data[59];uint64_t vt,fn;uint32_t flags;
    if(!snapshot(list[lo].ptr,data,sizeof data))return -1;
    memcpy(&vt,data,8);memcpy(&flags,data+52,4);
    if(vt<65536||vt>0x7fffffffffd7ULL||!snapshot(vt+40,&fn,8)||fn!=imageBase+0x04df8430)return -1;
    return data[58]==2&&!data[56]&&!data[57]&&((flags&2)||!(flags&1));
}
static bool quickVisible,checkQuick;
static enum Screen interfaceState(void){
    quickVisible=false;
    static Entry list[4096];
    uint64_t manager,modal;
    Table t={0};uint32_t state;uint8_t frontend;uint16_t pause;
    if(!snapshot(imageBase+0x09848c01,&frontend,1)||!snapshot(imageBase+0x0abbe2e0,&pause,2))return UNKNOWN;
    if(frontend||pause)return PAUSED;
    if(!snapshot(imageBase+0x0999abd8,&manager,8)||manager<65536||manager>0x7fffffffffdfULL||
       !snapshot(manager+32,&t,10)||!t.count||t.count>4096||
       !snapshot(t.entries,list,t.count*sizeof(*list)))return UNKNOWN;
    int shop=visible(list,t.count,0x4ce02008);
    if(shop==1)return SHOP;
    if(visible(list,t.count,0x01c46ad2)==1)return PAUSED;
    // Tequila mouselook.rs HUD_QUICK_SELECT. Reuse the existing HUD table.
    if(checkQuick)quickVisible=visible(list,t.count,0x2c790e9c)==1;
    if(snapshot(imageBase+0x09e24df8,&modal,8)&&modal>=65536&&modal<=0x7fffffffffebULL&&
       snapshot(modal+20,&state,4)&&state)return MODAL;
    // Some worlds don't instantiate the shop component until the first visit.
    if(shop<0){
        static bool warned;
        if(!warned){note("GK1000: shop component unavailable; modal guard only");warned=true;}
    }
    return WORLD;
}
static bool yieldUI(enum Screen s){
    if(s!=WORLD){
        if(!suspended){
            note(s==SHOP?"GK1000: shop pass-through":s==MODAL?"GK1000: modal pass-through":
                s==PAUSED?"GK1000: pause pass-through":"GK1000: HUD unavailable; pass-through");
            controls((Input){0},false,false,false,0);
            ramp.running=false;
        }
        suspended=true;clearTicks=0;
        return true;
    }
    if(!suspended)return false;
    // Prevent the final menu key from becoming a throttle or movement request.
    if(key(forwardKey)||key(leftMove)||key(backKey)||key(rightKey)||key(minusKey)||key(plusKey)||key(27)){
        clearTicks=0;return true;
    }
    if(++clearTicks<2)return true;
    suspended=false;note("GK1000: gameplay resumed");return false;
}
