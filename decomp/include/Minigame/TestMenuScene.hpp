#pragma once

#include "Entity/Process.hpp"
#include "Minigame/ListMenuScene.hpp"

namespace Minigame {

// The developers' list of the multiplayer games, by their own names. Only "ROM VS FAKE CHILD" in DebugMenuScene leads
// here, through the lobby.
class TestMenuScene : public ListMenuScene {
public:
    enum { ITEM_COUNT = 27 };

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual ~TestMenuScene();
    virtual void initItems();
    virtual const char* getItemName(s32 index);
    virtual void select(s32 index);
};
CHECK_SIZEOF(TestMenuScene, 0x7C);

Object* createTestMenuScene();
extern ObjectProfile testMenuSceneProfile;

}
