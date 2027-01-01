#!/usr/bin/env python3
"""Exercise the actual status.c with deterministic platform service doubles."""
import pathlib
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = r"""
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <threads.h>
typedef int32_t s32;
typedef enum { AssetId_test, AssetId_Max } AssetId;
bool statusInit(void);
void statusExit(void);
bool statusGet(bool*, AssetId*, bool*, s32*);
bool netstatusGetDetails(AssetId*);
bool thermalstatusInit(void);
void thermalstatusExit(void);
bool thermalstatusGetDetails(s32*);
"""
HARNESS = r"""
#include "status.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
static atomic_uint init_calls, close_calls, poll_calls;
static bool network_available;
bool netstatusGetDetails(AssetId *id) {
    atomic_fetch_add(&poll_calls,1);
    if (!network_available) return false; /* deliberately leaves output untouched */
    *id = AssetId_test;
    return true;
}
bool thermalstatusInit(void) { atomic_fetch_add(&init_calls,1); return true; }
void thermalstatusExit(void) { atomic_fetch_add(&close_calls,1); }
bool thermalstatusGetDetails(s32 *temperature) { (void)temperature; return false; }
static void sleep_ms(long ms) {
    struct timespec t={ms/1000,(ms%1000)*1000000};
    thrd_sleep(&t,NULL);
}
static bool get(void) {
    bool net=true,temp=true; AssetId id=AssetId_test; s32 degrees=123;
    if (!statusGet(&net,&id,&temp,&degrees)) return false;
    assert(net==network_available);
    assert(id==(network_available?AssetId_test:AssetId_Max));
    assert(!temp && degrees==0);
    return true;
}
int main(void) {
    assert(!get());
    for(unsigned i=0;i<500;i++) {
        assert(statusInit()); statusExit(); assert(!get());
    }
    assert(atomic_load(&poll_calls)==0);
    for(unsigned i=0;i<2;i++) {
        network_available=(i==1);
        assert(statusInit());
        assert(!get());
        unsigned before=atomic_load(&poll_calls);
        sleep_ms(100);
        assert(atomic_load(&poll_calls)==before); /* no monotonic/UTC spin */
        for(unsigned j=0;j<150 && !get();j++) sleep_ms(10);
        assert(get());
        assert(atomic_load(&poll_calls)==before+1);
        statusExit();
        assert(!get());
    }
    assert(atomic_load(&init_calls)==atomic_load(&close_calls));
    puts("PASS status: 500 immediate exits, 2 one-second UTC polls, unavailable data, restart and balanced teardown");
    return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="plaza-status-") as directory:
    path = pathlib.Path(directory)
    shutil.copyfile(ROOT / "common/status.c", path / "status.c")
    (path / "status.h").write_text(HEADER)
    (path / "main.c").write_text(HARNESS)
    exe = path / "test-status"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", "-pthread", str(path / "status.c"),
                    str(path / "main.c"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], timeout=15, check=True)
