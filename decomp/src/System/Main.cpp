#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Os.hpp"
#include "System/App.hpp"

// Decides between the game and the minigames, by what the program before this one left (App::reset()) or what kind of
// program another console sent over.
extern "C" void NitroMain()
{
    u32 target;
    u32 scene;
    if (Wifi::isMultiBootChild()) {
        target = Net::checkMultiBootGgid() ? App::BOOT_GAME : App::BOOT_MINIGAMES;
        scene = App::BOOT_FIRST;
    } else {
        u32 resetParam = OS_GetResetParameter();
        target = resetParam & 0xF;
        scene = (resetParam & 0xF00) >> 8;
    }
    u32 param = APP_GET_RESET_PARAM(OS_GetResetParameter());
    App::setBootTarget(target);
    App::setBootScene(scene);
    App::setBootParam(param);
    for (;;)
        App::branchToMain();
}
