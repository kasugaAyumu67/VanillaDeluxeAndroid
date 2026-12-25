#pragma once

#include "Net/Wifi.hpp"

namespace Minigame {

// What the console's download menu shows of the minigames, as Net::gameInfoUS does for Mario vs. Luigi.
extern MBGameRegistry gameInfoEU;
extern MBGameRegistry gameInfoJP;
extern MBGameRegistry gameInfoUS;

MBGameRegistry* getGameInfo();
u32 getGgid();

}
