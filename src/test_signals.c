#define main regressionSuite
#include "test.c"
#undef main
int main(void){
 vise_host_api_v1 host={.log=say,.target_image=image,.is_menu_open=menu,.resolve_native_name=lookup,.invoke_native=invoke,
 .query_capability=cap,.register_hook=attach,.unregister_hook=detach};
 h=&host;sigEnabled=2;walkWanted=driveWanted=true;
 run("");run("");assert(driverReads);
 run("Q");run("");assert(lights==2);
 for(int i=0;i<20;i++){
   run("E");assert(!button(13,256));run("");assert(!lights);run("");assert(lights==1);
   run("Q");run("");assert(!lights);run("");assert(lights==2);
 }
 run("E");run("");run("");assert(lights==1);
 for(int n=0;n<24;n++){run("Q");run("");run("");assert(lights==(n%2?0:2));}
 run("E");run("");assert(lights==1);
 run("E");run("");assert(!lights);
 run("E");ms+=280;run("E");assert(button(13,256)==256);run("");assert(!lights);
 run("E");run("EQ");assert(button(13,256)==256);run("");
 run("E");run("");assert(lights==1);run("E");run("");assert(!lights);
 run("Q");run("");assert(lights==2);run("Q");run("");assert(!lights);
 int base=writes;
 run("E");run("EQ");run("E");run("");
 run("Q");ms+=300;run("");
 passenger=1;run("Q");run("");run("E");run("EQ");run("");passenger=0;
 run("E");passenger=1;run("");passenger=0;
 run("Q");model++;run("");
 car=false;run("Q");run("");car=true;
 quick=true;run("Q");run("");quick=false;
 modal=true;run("E");run("");modal=false;
 run("Q");focus=false;run("");focus=true;run("");
 menuOpen=true;run("Q");run("");menuOpen=false;run("");
 assert(writes==base);
 run("Q");run("");assert(lights==2);
 // Simulate the game clearing the signal between input frames.
 lights=0;run("");assert(lights==2);
 for(int i=0;i<20;i++){
   run("Q");assert(button(3,2048)==0);run("");assert(lights==0);
   run("Q");assert(button(3,2048)==0);run("");assert(lights==2);
 }
 run("Q");run("");assert(!lights);
 run("\342");assert(button(3,0)==2048);run("\334");assert(button(3,0)==2048);run("");assert(!button(3,0));
 run("E");run("EQ");assert(button(3,2048)==2048);run("Q");assert(button(3,2048)==2048);run("");assert(!lights);
 run("Q\002");assert(button(3,2048)==2048);run("");
 run("Q\011");assert(button(3,2048)==2048);run("");
 passenger=1;run("Q");assert(button(3,2048)==2048);run("");passenger=0;
 car=false;run("Q");assert(button(3,2048)==2048);run("");
 car=true;run("");run("Q");run("");assert(lights==2);
 puts("PASS driver indicators");
}
