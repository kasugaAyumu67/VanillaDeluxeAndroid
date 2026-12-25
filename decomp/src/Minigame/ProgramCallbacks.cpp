#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"

namespace Minigame {

#define LID_OPENED_SFX 13
#define LID_CLOSED_SFX 12

s32 updateTask()
{
    if (Sound::ready)
        Sound::update();
    return 0;
}

s32 postLidOpened()
{
    Sound::muted = false;
    Sound::unmute();
    return 0;
}

s32 onLidOpenedMultiBoot()
{
    return playLidSFX(LID_OPENED_SFX, 120);
}

s32 onLidClosedMultiBoot()
{
    return playLidSFX(LID_CLOSED_SFX, 60);
}

s32 playLidSFX(u32 sfxID, s32 length)
{
    if (Net::connectionState == Net::NET_ERROR)
        return 0;
    Sound::playSFX(sfxID);
    return length;
}

s32 preLidClosed()
{
    Sound::muted = true;
    Sound::mute();
    return 0;
}

}
