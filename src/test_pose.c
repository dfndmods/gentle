#define main regressionSuite
#include "test.c"
#undef main
static vise_status_t poseLookup(void *u,vise_str_view_t n,uint64_t *id){
 assert(!strstr(n.data,"OBJECT::")&&!strstr(n.data,"SCENARIO_POINT")&&!strstr(n.data,"SET_ENTITY_COORDS")&&!strstr(n.data,"REQUEST_MODEL"));
 return lookup(u,n,id);
}
int main(void){
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=poseLookup,.invoke_native=invoke,
 .query_capability=cap,.register_hook=attach,.unregister_hook=detach};
 h=&host;car=false;run("");run("");
 for(int i=0;i<INum;i++){poseLookup(NULL,view(idleNames[i]),&iid[i]);iid[i]=100+i;}
 idleReady=true;male=true;
 for(scene=2;scene<=3;scene++){
   HOLD_IDLE();run("");ms+=6000;run("");
   assert(confirmedIdle&&playing&&!idleStretch&&button(12,64)==64);
   run("W");assert(!playing&&!idleOwn);
 }
 for(int i=0;i<100;i++){
   unsigned v=idleVariant(I_WAIT,i,false);assert(v!=0x65591ABBu&&v!=0xD9FB3C93u);
   assert(idleVariant(I_RAIL,i,false)!=0xB16F0A09u);
 }
 puts("PASS in-place wall and car leans, arrow passthrough, movement exit and character filters");
}
