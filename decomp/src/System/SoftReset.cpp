#include "System/SoftReset.hpp"
#include "Net/Net.hpp"
#include "System/Input.hpp"

namespace SoftReset {

u8 requested;
Listener* listener;
u8 disabled = true;
u8 waitRelease = true;

void Listener::onReset()
{
}

Listener::~Listener()
{
}

Listener::Listener()
{
}

void update()
{
    if (requested)
        return;
    if (waitRelease) {
        if (!Input::softResetHeld)
            waitRelease = false;
        return;
    }
    if (disabled || !Input::softResetHeld)
        return;
    if (Wifi::isMultiBootChild())
        Net::signalTimeout();
    else {
        requested = true;
        waitRelease = true;
    }
}

void finish()
{
    requested = false;
    if (listener != NULL)
        listener->onReset();
}

}
