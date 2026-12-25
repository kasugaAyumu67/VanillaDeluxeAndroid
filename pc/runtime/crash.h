// A crash's report in the session log: the exception, the faulting address and a stack as
// module + offset, and the game's last state, then the program ends as it would have.
#pragma once
#include <string>

namespace crash
{
// Installs the handlers. state() is called from the handler for the game's last state (keep it
// simple: no allocation-heavy work, no locks).
void Install(std::string (*state)());
}
