#pragma once

#include "Graphics/Animation.hpp"
#include "Graphics/FrameCtrl.hpp"
#include "Graphics/Model.hpp"

// The cap when it isn't on the head.
class PlayerCap {
public:
    struct CapAnimation {
        u32 index[2][2];            // in the file, by player and whether they are small
        FrameCtrl::Type type;
        fx32 speed;
        u16 startFrame;
    };

    Model model;
    Animation animation;
    FrameCtrl frameController;
    u8 playerID;
    s8 animType;                    // -1: none

    PlayerCap();
    virtual ~PlayerCap();

    bool create(u8 playerID);
    void setAnimation(u8 animType, int smallPlayer);
    bool render(int skip, fx32 frame, s8 texPalette, u16 diffuse, u16 ambient, int toon);     // frame: the body's
    static bool loadResources();

    static const u32 modelFileIDs[2];               // by player
    static const u16 paletteOffsets[4];             // by texPalette
    static const CapAnimation capAnimations[9];     // by animType
    static u16 paletteParams[2];                    // of the models as they were loaded
    static u32 textureParams[2];
};
CHECK_SIZEOF(PlayerCap, 0xC4);

// The blue shell on the back, or around the player.
class PlayerShell {
public:
    Model model;

    PlayerShell();
    virtual ~PlayerShell();

    bool create();
    bool render(int skip, s8 texPalette, u16 diffuse, u16 ambient, int toon);
    static bool loadResources();

    static u16 paletteParams;                       // of the model as it was loaded
    static u32 textureParams;
};
CHECK_SIZEOF(PlayerShell, 0x94);

// Mario or Luigi: a small and a large body, heads, a cap and a shell, and up to three animations at once.
class PlayerModel {
public:
    enum ModelState { MODEL_LARGE, MODEL_SMALL };
    enum HeadState { HEAD_CAP, HEAD_NO_CAP, HEAD_DEAD, HEAD_DEAD_NO_CAP };

    enum Flag {                     // what is drawn apart from the body, bits
        RENDER_SEPARATE_CAP = 2,
        RENDER_NO_CAP_HEAD = 4,
        RENDER_DEAD_HEAD = 8,
        RENDER_SHELL = 0x10
    };

    struct ModelCollection {
        Model* body;
        Model* heads[4];            // by HeadState
    };

    struct HeadAnimation {
        u32 index;                  // in the player's file
        FrameCtrl::Type type;
        fx32 speed;
        u16 startFrame;
    };

    struct NodeTransforms {         // where these joints were drawn last
        MtxFx43 rightWrist;
        MtxFx43 leftWrist;
        MtxFx43 rightAnkle;
        MtxFx43 leftAnkle;
        MtxFx43 face;
        MtxFx43 body;
        MtxFx43 leftArm;
        MtxFx43 rightArm;
        MtxFx43 leftLeg;
        MtxFx43 rightLeg;
    };

    void* currentBodyAnmResource;
    void* lastBodyAnmResource;
    void* partialBodyAnmResource;
    NNSG3dAnmObj* bodyAnimations[2];
    NNSG3dAnmObj* partialBodyAnimation;
    u16* bodyAnimationMapData;
    void* headAnmResource;
    NNSG3dAnmObj* headAnimation;
    FrameCtrl bodyFrameController;
    FrameCtrl partialBodyFrameController;
    ModelCollection models[2];      // by ModelState
    FrameCtrl headFrameController;
    PlayerCap cap;
    PlayerShell shell;
    NodeTransforms nodeTransforms;
    fx32 bodyAnmBlendRatio;
    fx32 bodyAnmBlendStep;
    u32 activeAnimationIndex;       // in bodyAnimations; the other one fades out
    u32 animationNodeDisableIndex;
    u32 partialBodyActive;
    u8 playerID;
    s8 modelState;                  // ModelState
    s8 headState;                   // HeadState
    u8 flags;                       // Flag

    PlayerModel();
    virtual ~PlayerModel();

    bool create(u8 playerID, u32 animationFileID);
    bool loadBody(u32 animationFileID);
    bool loadHead();
    void setBodyModelOwner(void* owner);
    void setBodyModelCallback(NNSG3dSbcCallBackFunc callback);
    void render(MtxFx43& bodyModelMatrix, Vec3& scale, s8 texPalette, int skip, u16 diffuse, u16 ambient, int toon);
    void enableBodyToon(Model& model);
    void enableHeadToon(Model& model);
    void disableBodyToon(Model& model);
    void disableHeadToon(Model& model);
    void restoreTextures();
    void setBodyAnimation(void* anmResource, u32 blendSteps, FrameCtrl::Type type, fx32 speed, u16 startFrame);
    void switchBodyAnimations(u32 sourceModel, u32 targetModel);
    void setHeadAnimation(void* anmResource, FrameCtrl::Type type, fx32 speed, u16 startFrame);
    void update();
    bool animationFinished() const;
    void setCurrentAnimationFrame(u16 frame);
    u16 getCurrentAnimationFrame() const;
    fx32 getFullAnimationFrame() const;
    u16 getAnimationFrameCount() const;
    void setAnimationSpeed(fx32 speed);
    fx32 getAnimationSpeed() const;
    bool animationPassing(s16 targetFrame) const;
    void initPartialAnimation(void* anmResource, FrameCtrl::Type type, fx32 speed, u16 startFrame);
    void startPartialAnimation(u32 nodeDisableIndex);
    void endPartialAnimation();
    void updatePartialAnimation();
    void saveNodeTransforms();

    Model* getBody() { return models[modelState].body; }
    Model* getHead() { return models[modelState].heads[headState]; }
    NNSG3dAnmObj* getActiveAnimation() { return bodyAnimations[activeAnimationIndex]; }
    NNSG3dAnmObj* getFadingAnimation() { return bodyAnimations[activeAnimationIndex ^ 1]; }

    static const u32 headPatternFileIDs[2];             // by player
    static const HeadAnimation marioHeadAnimations[9];
    static const HeadAnimation luigiHeadAnimations[9];
    static const HeadAnimation* const headAnimations[2];
    static const u32 bodyModelIDs[2];                   // by ModelState
    static const u32 bodyModelFileIDs[2];               // by player
    static const u32 headModelIDs[2][2];                // by player and ModelState
    static const u32 headModelFileIDs[2][4];            // by player and HeadState
    static const u16 bodyPaletteOffsets[4];             // by texPalette
    static const u16 headPaletteOffsets[4];

    // In Game::playerPaletteParams and Game::playerTextureParams, by player and ModelState; of a head the first of its
    // materials, by HeadState.
    static const u32 bodyPaletteSlots[2][2];
    static const u32 capHeadPaletteSlots[2][2];
    static const u32 deadHeadPaletteSlots[2][2];
    static u32 deadBodyTextureSlots[2][2];
    static u32 deadHeadTextureSlots[2][2][4];
};
CHECK_SIZEOF(PlayerModel, 0x3C4);
