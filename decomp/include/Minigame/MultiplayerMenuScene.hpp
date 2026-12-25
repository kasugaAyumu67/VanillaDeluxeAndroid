#pragma once

#include "Entity/Process.hpp"
#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// "Shuffle" and "Free Play". Only the parent can touch them.
class MatchModeButton : public SlidingSprite {
public:
    MatchModeButton();
    virtual ~MatchModeButton();

    bool isPressed();                   // only once
    void drawMode(s32 index);
    void setup(s32 index);
};
CHECK_SIZEOF(MatchModeButton, 0x40);

// The first menu once all players are there: how they want to play.
class MultiplayerMenuScene : public Scene {
public:
    enum Step { FADE_IN, WAIT, CHOOSE, DONE };

    ScorePlate plates[4];
    MatchModeButton buttons[2];         // MatchMode - 1
    s32 unk224;                         // nobody reads these two
    s32 unk228;
    u16 timer;
    u8 step;                            // Step

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MultiplayerMenuScene();
};
CHECK_SIZEOF(MultiplayerMenuScene, 0x230);

Object* createMultiplayerMenuScene();
extern ObjectProfile multiplayerMenuSceneProfile;

}
