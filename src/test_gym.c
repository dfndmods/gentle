#define main regressionSuite
#include "test.c"
#undef main
static unsigned notifications,probes;
static GymHandler send[3];
static void VISE_CALL original(void *arg){assert(arg==&ms);notifications++;}
static vise_status_t gymLookup(void*u,vise_str_view_t n,uint64_t *id){
 if(!strcmp(n.data,"STATS::_STAT_GYM_EXERCISE_STARTED"))*id=0x2D863BDBD9D067A5ULL;
 else if(!strcmp(n.data,"STATS::_STAT_GYM_EXERCISE_RESULT"))*id=0xE5DA754A18F1D809ULL;
 else if(!strcmp(n.data,"STATS::_STAT_GYM_EXITED"))*id=0x9B600506AF390D26ULL;
 else if(!strcmp(n.data,"PAD::IS_CONTROL_ENABLED")||!strncmp(n.data,"SCRIPT::",8))return VISE_ERR_NOT_FOUND;
 else return lookup(u,n,id);
 return VISE_OK;
}
static vise_status_t gymAttach(void*u,const vise_hook_desc_v1*d,vise_handle_t*out){
 int i=d->target_rva==0x4463AB0?0:d->target_rva==0x4463A50?1:d->target_rva==0x4463B00?2:-1;
 if(i<0)return attach(u,d,out);
 *d->original=original;send[i]=d->detour;out->id=5+i;return VISE_OK;
}
static vise_status_t trace(void*u,uint64_t id,vise_native_ctx_v1*c){
 probes++;return invoke(u,id,c);
}
int main(void){
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=gymLookup,.invoke_native=trace,
 .query_capability=cap,.register_hook=gymAttach,.unregister_hook=detach};
 h=&host;car=false;run("");run("");run("W");run("");
 run("\001\002");assert(!gymLive&&!controlsId&&!gymThreads);run("");
 int walk=settings.walk;
 assert(send[0]&&send[1]&&send[2]);send[0](&ms);run("");
 wheelRaw=120;run("\001\002");assert(gymLive&&gymOwned&&gymLevel==55&&settings.walk==walk);
 unsigned before=probes;
 for(int i=0;i<12;i++)run("\001\002");
 assert(probes-before<=12); // pause query only
 run("");assert(gymPressure>0&&gymPressure<100);
 send[1](&ms);run("");assert(!exerciseUntil&&!gymOwned&&!gymLive);
 send[0](&ms);run("\001\002");assert(gymLive);
 run("R");assert(!gymLive&&!exerciseUntil);run("");
 send[0](&ms);run("\001\002");send[2](&ms);run("");assert(!gymLive&&!gymOwned&&!exerciseUntil);
 send[0](&ms);run("");ms+=31000;run("\001\002");assert(!gymLive);
 assert(notifications==6);
 puts("PASS gym events without legacy lookups, release, wheel isolation and cleanup");
}
