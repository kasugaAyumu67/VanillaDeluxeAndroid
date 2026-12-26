/* harness.c -- runs the wasm2c'd game on x86-64 with the host calls logged, to see how far the start goes.
 * Not the host: every PCH_* answer here is a placeholder (reads return 0, waits return at once). The watchdog ends the
 * run after WATCHDOG seconds, printing the last calls, so a stuck start shows where it is stuck. */
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "decomp.h"

struct w2c_env { int unused; };
static w2c_0x24decomp0x2Ewasm g;
static struct w2c_env env;
static unsigned long calls[16];
static const char* names[16] = {"PCH_read16", "PCH_write16", "PCH_copySome", "PCH_fillSome", "PCH_sendSome", "PCH_wait",
                                "PCH_stop", "OS_SaveContext", "OS_LoadContext", "PC_startThread"};
enum { READ16, WRITE16, COPY, FILL, SEND, WAIT, STOP, SAVECTX, LOADCTX, STARTTHREAD };
static unsigned char* mem(void) { return w2c_0x24decomp0x2Ewasm_memory(&g)->data; }
static unsigned long memsize(void) { return w2c_0x24decomp0x2Ewasm_memory(&g)->size; }
#define COUNT(k) (calls[k]++)

static void report(const char* why) {
    fprintf(stderr, "[harness] %s after:", why);
    for (int i = 0; i < 10; i++) fprintf(stderr, " %s=%lu", names[i], calls[i]);
    fprintf(stderr, "\n");
}
static void watchdog(int sig) { (void)sig; report("watchdog"); _exit(3); }

/* A placeholder ARM7: its PXI sync number (the low nibble of REG_PXI_SYNC, 0x04000180) counts up at every read, so the
 * ARM9's handshake in PXI_InitFifo sees the other processor answer. Everything else reads as 0. */
static u32 arm7Sync;
u32 w2c_env_PCH_read16(struct w2c_env* e, u32 a) {
    (void)e; COUNT(READ16);
    if (a == 0x04000180) return arm7Sync++ & 0xF;
    return 0;
}
void w2c_env_PCH_write16(struct w2c_env* e, u32 a, u32 v) { (void)e; (void)a; (void)v; COUNT(WRITE16); }
u32 w2c_env_PCH_copySome(struct w2c_env* e, u32 from, u32 to, u32 size, u32 unit) {
    (void)e; (void)unit; COUNT(COPY);
    if (from + size <= memsize() && to + size <= memsize()) memmove(mem() + to, mem() + from, size);
    return size;
}
u32 w2c_env_PCH_fillSome(struct w2c_env* e, u32 value, u32 to, u32 size, u32 unit) {
    (void)e; (void)unit; COUNT(FILL);
    if (to + size <= memsize()) memset(mem() + to, value, size);
    return size;
}
u32 w2c_env_PCH_sendSome(struct w2c_env* e, u32 from, u32 to, u32 size) { (void)e; (void)from; (void)to; COUNT(SEND); return size; }
void w2c_env_PCH_wait(struct w2c_env* e, u32 cycles) { (void)e; (void)cycles; COUNT(WAIT); }
void w2c_env_PCH_stop(struct w2c_env* e, u32 why) {
    (void)e; COUNT(STOP);
    fprintf(stderr, "[harness] PCH_stop: %s\n", (why < memsize()) ? (char*)mem() + why : "(bad pointer)");
    report("PCH_stop");
    _exit(2);
}
u32 w2c_env_OS_SaveContext(struct w2c_env* e, u32 ctx) { (void)e; (void)ctx; COUNT(SAVECTX); return 0; }
void w2c_env_OS_LoadContext(struct w2c_env* e, u32 ctx) { (void)e; (void)ctx; COUNT(LOADCTX); }
void w2c_env_PC_startThread(struct w2c_env* e, u32 arg) { (void)e; (void)arg; COUNT(STARTTHREAD); }
f64 w2c_env_sin(struct w2c_env* e, f64 x) { (void)e; return sin(x); }
f64 w2c_env_cos(struct w2c_env* e, f64 x) { (void)e; return cos(x); }
f64 w2c_env_atan2(struct w2c_env* e, f64 y, f64 x) { (void)e; return atan2(y, x); }

int main(int argc, char** argv) {
    unsigned seconds = argc > 1 ? (unsigned)atoi(argv[1]) : 5;
    wasm_rt_init();
    signal(SIGALRM, watchdog);
    alarm(seconds);
    wasm2c_0x24decomp0x2Ewasm_instantiate(&g, &env);
    fprintf(stderr, "[harness] instantiated: memory %lu bytes\n", memsize());
    w2c_0x24decomp0x2Ewasm_PC_start(&g);
    report("PC_start returned");
    wasm2c_0x24decomp0x2Ewasm_free(&g);
    return 0;
}
