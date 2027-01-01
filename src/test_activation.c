#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "activation.h"
int main(void){
 for(int i=0;i<10000;i++){
    Activation a={0};
    for(int j=0;j<100;j++)assert(!wakeOnInput(&a,true,true));
    assert(!wakeOnInput(&a,true,false));
    assert(!wakeOnInput(&a,false,true));
    assert(!wakeOnInput(&a,true,true));
    assert(!wakeOnInput(&a,true,false));
    assert(!a.started&&wakeOnInput(&a,true,true));
    assert(a.started);
    for(int j=0;j<100;j++)assert(!wakeOnInput(&a,j%2,j%3));
 }
 puts("PASS 10000 cold starts, held keys, focus changes, one activation");
}
