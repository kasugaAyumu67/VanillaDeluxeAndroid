#pragma once

#include "Player/PlayerModel.hpp"

// A player's model with the animations of the title screen's demo.
class TitlePlayerModel {
public:
    enum Size { SIZE_SMALL, SIZE_LARGE, SIZE_COUNT };

    enum AnimationID {
        ANIMATION_WALK,
        ANIMATION_DASH,
        ANIMATION_RUN,
        ANIMATION_JUMP,
        ANIMATION_LAND,
        ANIMATION_TURN,
        ANIMATION_TURNED,
        ANIMATION_BRAKE,
        ANIMATION_NOTICE,
        ANIMATION_WATCH,
        ANIMATION_SURPRISE_1,
        ANIMATION_PERSON,
        ANIMATION_NOTICE_BOWSER_JR,
        ANIMATION_SURPRISE_2,
        ANIMATION_LOOK_UP,
        ANIMATION_LUIGI_RUN,
        ANIMATION_LUIGI_WAIT,
        ANIMATION_LUIGI_WALK,
        ANIMATION_COUNT
    };

    struct Look {                   // of a size
        s8 modelState;              // PlayerModel::ModelState
        s8 palette;
    };

    struct AnimationSettings {
        u32 fileID;
        u32 unk4;                   // the same numbers as in animationNumbers; not read
        fx32 speed;                 // backwards when it is negative
        FrameCtrl::Type type;
        u32 unk10;                  // not read
        s32 headAnimationID;
    };
    CHECK_SIZEOF(AnimationSettings, 0x18);

    PlayerModel model;
    const Look* look;
    s32 animationID;                // AnimationID
    s32 headAnimationID;            // in PlayerModel::headAnimations
    u8 playerID;                    // Character
    s8 modelState;
    s8 size;                        // Size

    TitlePlayerModel();
    virtual ~TitlePlayerModel();

    static bool loadResources();    // the files of both players
    bool create(u8 character, s32 animation);
    void render(Vec3& scale);       // at Game::modelMatrix
    void update();
    void setAnimation(s32 animation, bool keepFrame);
    void setHeadAnimation(s32 animation);
    void setSize(s32 newSize);

private:
    void setModelState(s32 newState);

    static const Look looks[SIZE_COUNT];
    static const u32 animationNumbers[ANIMATION_COUNT];             // in the file
    static const AnimationSettings animationSettings[ANIMATION_COUNT];
};
CHECK_SIZEOF(TitlePlayerModel, 0x3D8);
