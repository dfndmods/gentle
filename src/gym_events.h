// VISE native map 1.0.2.1. Observe the game's own notifications, never
// generate stats. All gameplay and logging stay on the script thread.
enum { GYM_START=1,GYM_RESULT,GYM_EXIT };
static _Atomic unsigned gymEvent;
typedef void (VISE_CALL *GymHandler)(void *);
static void *gymNext[3];
static void gymNotify(unsigned event,void *ctx){
    ((GymHandler)gymNext[event-1])(ctx);
    atomic_store(&gymEvent,event);
}
static void VISE_CALL gymStarted(void *ctx){gymNotify(GYM_START,ctx);}
static void VISE_CALL gymResult(void *ctx){gymNotify(GYM_RESULT,ctx);}
static void VISE_CALL gymExited(void *ctx){gymNotify(GYM_EXIT,ctx);}
static void installGymEvents(void){
    static bool tried;
    if(tried)return;
    tried=true;
    static const char *names[]={"STATS::_STAT_GYM_EXERCISE_STARTED","STATS::_STAT_GYM_EXERCISE_RESULT","STATS::_STAT_GYM_EXITED"};
    static const uint64_t hashes[]={0x2D863BDBD9D067A5ULL,0xE5DA754A18F1D809ULL,0x9B600506AF390D26ULL};
    static const unsigned offsets[]={0x04463AB0,0x04463A50,0x04463B00};
    static const GymHandler handlers[]={gymStarted,gymResult,gymExited};
    static vise_handle_t handles[3];
    uint64_t hash=0;
    for(int j=0;j<3;j++)if(!resolve(names[j],&hash)||hash!=hashes[j]){
        note("Gentle Gym: event map unavailable");return;
    }
    // Install exit paths first. Do not arm on partial registration.
    for(int j=2;j>=0;j--){
        vise_hook_desc_v1 d={.size=sizeof d,.target_rva=offsets[j],
            .original=&gymNext[j],.detour=(void*)handlers[j]};
        vise_status_t rc=h->register_hook(h->ctx,&d,&handles[j]);
        if(rc!=VISE_OK){
            for(int k=j+1;k<3;k++)h->unregister_hook(h->ctx,handles[k]);
            char msg[96];snprintf(msg,sizeof msg,"Gentle Gym: event %d unavailable status=%d",j+1,rc);
            note(msg);return;
        }
    }
    note("Gentle Gym: exercise events ready");
}
