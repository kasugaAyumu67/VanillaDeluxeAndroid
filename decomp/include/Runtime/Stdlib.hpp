#pragma once

// The compiler's C library: the end of the program, signals and strings (Nitro/Std.hpp has what others call).
#include "Nitro/Os.hpp"
#include "Nitro/Std.hpp"

enum { SIGABRT = 1, SIGNAL_COUNT = 7 };

typedef void (*ExitFunc)();
typedef void (*SignalHandler)(s32 signal);

#define SIG_DFL ((SignalHandler)0)
#define SIG_IGN ((SignalHandler)1)

const s32 ATEXIT_MAX = 64;

extern "C" {
extern ExitFunc atexit_funcs[ATEXIT_MAX];
extern s32 atexit_curr_func;            // how many there are
extern ExitFunc __console_exit;
extern ExitFunc __stdio_exit;
extern BOOL __aborting;
extern SignalHandler signal_funcs[SIGNAL_COUNT];    // from signal 1

void exit(int code);
void abort();
int raise(int signal);
void __exit(int code);
void _ExitProcess();
void sys_exit();
}

// What only one thread may use at a time. The same thread may enter again.
enum CriticalRegion {
    CRITICAL_REGION_ATEXIT = 0,
    CRITICAL_REGION_SIGNAL = 7,
    CRITICAL_REGION_COUNT = 9
};

extern "C" {
extern OSMutex __cs[CRITICAL_REGION_COUNT];
extern u32 __cs_id[CRITICAL_REGION_COUNT];      // the thread that is in it
extern s32 __cs_ref[CRITICAL_REGION_COUNT];     // how often
}

// The library takes OS_TryLockMutex's result the wrong way around. Who gets the mutex locks it a second time below and gives it
// back once, so that it stays theirs; who doesn't get it goes on without it.
inline void beginCriticalRegion(s32 region)
{
    if (!OS_TryLockMutex(&__cs[region])) {
        __cs_id[region] = OS_GetCurrentThread()->id;
        __cs_ref[region] = 1;
    } else if (__cs_id[region] == OS_GetCurrentThread()->id) {
        __cs_ref[region]++;
    } else {
        OS_LockMutex(&__cs[region]);
        __cs_id[region] = OS_GetCurrentThread()->id;
        __cs_ref[region] = 1;
    }
}

inline void endCriticalRegion(s32 region)
{
    if (--__cs_ref[region] == 0)
        OS_UnlockMutex(&__cs[region]);
}
