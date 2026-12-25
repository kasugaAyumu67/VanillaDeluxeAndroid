#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/TextBox.hpp"

// "Game Over": object 14, SCENE_GAME_OVER. GameOverScreen does it all.
class GameOverScene : public Scene {
public:
    GameOverScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~GameOverScene();

    static Object* construct();

    static const ObjectProfile profile;
};
CHECK_SIZEOF(GameOverScene, 0x64);

// One of the eight letters, which falls from above and bounces on its place.
class GameOverLetter {
public:
    typedef void (GameOverLetter::*StateFunction)();

    enum State { STATE_BEGIN, STATE_FALL, STATE_REST, STATE_COUNT };
    enum { LETTER_COUNT = 8, BOUNCE_COUNT = 4 };    // the first one is the fall

    u8 state;                                       // State
    u8 bounce;
    s32 time;                                       // since the last bounce
    s32 y;                                          // pixels
    fx32 exactY;
    fx32 lastY;
    s32 x;
    s32 restY;
    u8 index;                                       // also of its place in the layout

    GameOverLetter();
    ~GameOverLetter();

    void restState();
    void fallState();
    void beginState();
    void updateState();
    void render();

    static const s32 bounceSpeeds[BOUNCE_COUNT];
    static const s32 bounceGravities[BOUNCE_COUNT];
    static const s32 startY[LETTER_COUNT];
    static const StateFunction stateFunctions[STATE_COUNT];
    static GXOamAttr* const pictures[LETTER_COUNT];
};
CHECK_SIZEOF(GameOverLetter, 0x20);

// Object 0x13B: the letters, then the question whether to go on.
class GameOverScreen : public Actor {
public:
    enum { objectID = 0x13B };

    enum Step { STEP_LETTERS, STEP_QUESTION, STEP_LEAVE };
    enum Choice { CHOICE_CONTINUE, CHOICE_QUIT };

    GameOverLetter letters[GameOverLetter::LETTER_COUNT];
    TextBox textBox;
    Step step;
    s32 letterTimer;
    Choice choice;
    s32 musicTimer;

    GameOverScreen();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~GameOverScreen();

    void updateQuestion();
    void updateLetters();

    static Object* construct();

    static const ObjectProfile profile;
};
CHECK_SIZEOF(GameOverScreen, 0x2A8);
