#include "System/App.hpp"

void App::halt()
{
    terminated = true;
    terminate(NULL);
}
