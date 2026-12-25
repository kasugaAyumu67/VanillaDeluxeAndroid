#pragma once

#include "Entity/Process.hpp"
#include "Minigame/BackButton.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/TouchSprite.hpp"

namespace Minigame {

class GroupMenuButton : public SlidingSprite {
public:
    enum Index { CREATE_GROUP, JOIN_GROUP };

    s32 picture;                        // MenuSprite

    GroupMenuButton();
    virtual ~GroupMenuButton();
    virtual void draw();

    void setup(s32 index);
    bool isPressed();
};
CHECK_SIZEOF(GroupMenuButton, 0x44);

// Create Group (this console becomes the parent and sends the program to the others) or Join Group.
class GroupMenuScene : public Scene {
public:
    BackButton backButton;
    GroupMenuButton createButton;
    GroupMenuButton joinButton;
    s32 buttonsStarted;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~GroupMenuScene();
};
CHECK_SIZEOF(GroupMenuScene, 0x150);

Object* createGroupMenuScene();
extern ObjectProfile groupMenuSceneProfile;

}
