#include <stdint.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <assert.h>
#include <stdio.h>
#include "present.h"
int main(void){
    uint64_t now=100;
    assert(!presentReady(now));
    for(int cycle=0;cycle<10000;cycle++){
        now+=501;assert(!presentReady(now));
        observePresent(now);assert(!presentReady(now));
        for(int i=0;i<99;i++){now+=30;observePresent(now);assert(!presentReady(now));}
        now+=30;observePresent(now);assert(presentReady(now));
        now+=500;assert(!presentReady(now));observePresent(now);
        for(int i=0;i<20;i++){now+=200;observePresent(now);assert(!presentReady(now));}
    }
    puts("PASS 10000 delayed startups, interrupted overlay and sparse callbacks");
}
