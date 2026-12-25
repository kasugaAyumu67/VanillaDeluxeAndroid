#pragma once

#include "Graphics/OAM.hpp"

// What a console that gets the game by download play shows on its lower screen while it loads: Mario or Luigi of 1985
// grows with mushrooms and shrinks when a Goomba touches him. Both come from where Princess Peach stands.
class LoadingAnimation {
public:
    enum Size { SMALL, BIG, GIANT };

    typedef void (LoadingAnimation::*Function)();

    Function updateFunction;
    Function drawFunction;          // of the mushroom or Goomba
    OAM::Anim playerAnim;
    OAM::Anim goombaAnim;
    s16 playerX;                    // all in pixels
    s16 playerY;
    s16 startX;
    s16 startY;
    s16 goombaX;
    s16 goombaY;
    s16 mushroomX;
    s16 mushroomY;
    s16 textX;
    s16 textY;
    s16 peachX;
    s16 peachY;
    BOOL mushroomVisible;
    s32 blinkCount;                 // how often the size changed to and fro
    s32 blinkTimer;
    fx32 playerScale;
    fx32 nextScale;                 // never read
    s32 size;                       // Size
    s32 lostGames;                  // how often he was small when the Goomba had passed, up to 2
    s32 sizeTimer;                  // frames until the new size is there
    s32 invincibleTimer;            // he flickers
    u8 palette;                     // Character

    void create();
    void update();
    void draw();

    void startMushroom();
    void startGoomba();

private:
    void startGrowing();
    void startShrinking();
    void startGoombaLeaving();

    void updateMushroom();
    void updateGrowing();
    void updateGoomba();
    void updateShrinking();
    void updateGoombaLeaving();

    void drawMushroom();
    void drawGoomba();
    void drawPlayer();

    void blinkSize(fx32 evenScale, fx32 oddScale);

    static u16 backdropColor;       // black
};
CHECK_SIZEOF(LoadingAnimation, 0x80);

inline bool isSet(const LoadingAnimation::Function& function) { return *(const u32*)&function != 0; }

extern u8 vsCharacters[2];          // Character of each console in Mario vs. Luigi
