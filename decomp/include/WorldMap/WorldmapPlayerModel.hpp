#pragma once

#include "Player/PlayerModel.hpp"

// Mario or Luigi on the world map.
class WorldmapPlayerModel {
public:
    enum AnimationType {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,                   // back when the way isn't open
        ANIM_PIPE,
        ANIM_ENTER,                 // a stage
        ANIM_ALL_SPENT              // the last star coin
    };

    enum Powerup {
        MODEL_POWERUP_SMALL,
        MODEL_POWERUP_SUPER,
        MODEL_POWERUP_FIRE,
        MODEL_POWERUP_SHELL = 4
    };

    struct Look {
        s8 modelState;              // PlayerModel::ModelState
        s8 texPalette;
    };

    struct AnimationInfo {
        u32 fileID;
        u32 index;                  // in the file; idle, walking and running have their own for each player
        fx32 speed;
        FrameCtrl::Type type;
        u32 blendSteps;             // not used: it is always 0
        u32 headAnimation;
    };

    PlayerModel model;
    const Look* look;
    u32 animation;                  // AnimationType
    u32 headAnimation;
    u8 playerID;                    // Character
    s8 modelState;
    s8 powerup;                     // Powerup

    WorldmapPlayerModel();
    virtual ~WorldmapPlayerModel();

    bool create(u8 playerID, s8 powerup, u32 animation);    // powerup is a PowerupState
    void render(MtxFx43& matrix, Vec3& scale);
    void update(BOOL paused);
    void setAnimation(u32 animation, BOOL keepFrame);
    void setHeadAnimation(u32 animation);

    static bool loadFiles();

private:
    static const u32 runAnimations[2];              // by playerID
    static const u32 walkAnimations[2];
    static const u32 idleAnimations[2];             // a small player has the one in animations
    static const Look looks[6];                     // by Powerup
    static const AnimationInfo animations[6];       // by AnimationType
};
CHECK_SIZEOF(WorldmapPlayerModel, 0x3D8);
