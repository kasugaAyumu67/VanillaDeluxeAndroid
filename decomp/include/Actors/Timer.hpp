#pragma once

// A timer that stays at 0.
template <class T> inline void countDown(T& timer)
{
    if (timer != 0)
        timer--;
}
