#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Wifi.hpp"
#include "System/App.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

bool Minigame::loaded;
u8 Minigame::keyLogEnd;
u32 Minigame::heldKeys;
u32 Minigame::loopStep;
u16 Minigame::keyLog[32];
Random Minigame::random(1);

namespace Minigame {

#define COMMON_OVERLAY 130
#define PARTICLE_FILE 0x6C0

void load(void*)
{
    FS::Overlay::load(COMMON_OVERLAY);
    loaded = true;
    bool multiBoot = Wifi::isMultiBootChild();
    Sound::setup(multiBoot);
    if (multiBoot)
        setSoundMode((u8)Save::optionSave.soundMode);
    App::initFileCount(multiBoot);
    if (!multiBoot)
        Sound::loadGroup(0);
    setParticleFile((SPLArcHdr*)FS::loadExtFile(PARTICLE_FILE));
    App::preLidClosed = preLidClosed;
    if (Wifi::isMultiBootChild()) {
        App::onLidClosed = onLidClosedMultiBoot;
        App::onLidOpened = onLidOpenedMultiBoot;
    } else {
        App::onLidClosed = onLidClosed;
        App::onLidOpened = onLidOpened;
    }
    App::postLidOpened = postLidOpened;
    App::updateTask = updateTask;
}

void run()
{
    App::initialize();
    Memory::rootHeapPtr->setGroupID(2);
    init();
    Memory::rootHeapPtr->setGroupID(3);
    mainLoop();
}

}
