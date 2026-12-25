#include "Runtime/Stdlib.hpp"
#include "Runtime/Exception.hpp"
#include "Runtime/Stdio.hpp"

ExitFunc __console_exit;
ExitFunc __stdio_exit;
s32 atexit_curr_func;
BOOL __aborting;
ExitFunc atexit_funcs[64];
u32 __cs_id[9];
s32 __cs_ref[9];
OSMutex __cs[9];
SignalHandler signal_funcs[7];

void __exit(int code)
{
    beginCriticalRegion(CRITICAL_REGION_ATEXIT);
    while (atexit_curr_func > 0) {
        ExitFunc func = atexit_funcs[atexit_curr_func - 1];
        atexit_curr_func--;
        func();
    }
    endCriticalRegion(CRITICAL_REGION_ATEXIT);

    if (__console_exit != NULL) {
        __console_exit();
        __console_exit = NULL;
    }
    fflush(NULL);
    _ExitProcess();
}

void exit(int code)
{
    if (!__aborting) {
        __destroy_global_chain();
        if (__stdio_exit != NULL) {
            __stdio_exit();
            __stdio_exit = NULL;
        }
    }
    __exit(code);
}

void abort()
{
    raise(SIGABRT);
    __aborting = true;
    exit(1);
}

int abs(int value)
{
    return value < 0 ? -value : value;
}
