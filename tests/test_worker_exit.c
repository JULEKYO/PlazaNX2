/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <stdio.h>
#include <stdatomic.h>
#include "worker.h"
static atomic_uint tasks;
static void task(void *unused){(void)unused;atomic_fetch_add(&tasks,1);}
int main(void){
    /* Initialization and immediate shutdown must not need a ready signal. */
    for(unsigned i=0;i<1000;i++){assert(workerInit());workerExit();}
    /* A task scheduled before the thread enters its first wait must not vanish. */
    for(unsigned i=0;i<100;i++){
        unsigned expected=atomic_load(&tasks)+1;
        assert(workerInit());workerSchedule(task,NULL);
        while(atomic_load(&tasks)<expected)thrd_yield();
        workerExit();
    }
    puts("worker startup / task / shutdown regressions: PASS");
}
