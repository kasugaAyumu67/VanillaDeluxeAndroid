#include "Runtime/Stdlib.hpp"

int raise(int signal)
{
    if (signal < 1 || signal > SIGNAL_COUNT)
        return -1;

    beginCriticalRegion(CRITICAL_REGION_SIGNAL);
    SignalHandler handler = signal_funcs[signal - 1];
    if (handler != SIG_IGN)
        signal_funcs[signal - 1] = SIG_DFL;         // a handler gets it once
    endCriticalRegion(CRITICAL_REGION_SIGNAL);

    if (handler == SIG_IGN || (handler == SIG_DFL && signal == SIGABRT))
        return 0;
    if (handler == SIG_DFL)
        exit(0);
    handler(signal);
    return 0;
}
