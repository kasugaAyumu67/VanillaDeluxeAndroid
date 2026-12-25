#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"

// A picture that repeats itself all over the screen, in front of the stage: snow, haze, the light under water. Objects 0x11F
// to 0x12C, one for each picture. Its size is in the polygons' units: a screen pixel is FX16(1 / 256).
class ScreenEffect : public StageEntity {
public:
    typedef void (ScreenEffect::*StateFunction)();

    enum Kind {
        KIND_SEA_A,
        KIND_SEA_B,
        KIND_SNOW_A,
        KIND_SNOW_B,
        KIND_SNOW_C,
        KIND_SPARK_A,
        KIND_SPARK_B,
        KIND_SPARK_C,
        KIND_TREE_A,
        KIND_TREE_B,
        KIND_CLOUD,
        KIND_HAZE,
        KIND_THUNDERCLOUD,                  // both of them
        KIND_THUNDERCLOUD_B,                // unused
        KIND_COUNT
    };

    enum Setting {
        SETTING_SPEED_Y = 0xF,              // upward, in 1/8 pixels
        SETTING_SPEED_X = 0xF0,
        SETTING_FOLLOW_Y = 0xF00,           // how far it stays behind when the camera moves
        SETTING_FOLLOW_X = 0xF000,
        SETTING_OFFSET_Y = 0x30000,
        SETTING_OFFSET_X = 0xC0000,
        SETTING_SWAY_SPEED = 0xF00000,
        SETTING_SWAY_WIDTH = 0xF000000,
        SETTING_ALPHA_SHIFT = 20,           // five bits, of those that don't sway
        SETTING_DOWNWARD = 0x10000000,
        SETTING_LEFTWARD = 0x20000000,
        SETTING_SWAY_START = 0xC0000000
    };

    u32 unk3F4;
    u32 texImageParam;
    u32 texPlttBase;
    Vec3 origin;                            // the corner where drawing begins
    Vec2 cameraSteps;                       // how far it was moved on to stay on the screen: it repeats itself
    Vec2 texCoordStart;                     // what is drawn on each piece: from here
    Vec2 texCoordEnd;                       // to here
    Vec2 speed;
    Vec2 cameraFactor;                      // how much of the camera's movement it goes along with
    Vec2 texCoordOffset;
    Vec2 drawOffset;
    s16 pieceWidth;
    s16 pieceHeight;
    s16 width;                              // of all pieces
    s16 height;
    u16 kind;                               // Kind
    u16 swayAngle;
    u16 swaySpeed;
    fx32 swayWidth;
    fx32 sway;
    s32 alpha;
    s32 polygonID;                          // different ones: else one doesn't shine through the other

    ScreenEffect();
    virtual s32 onCreate();
    virtual bool preUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~ScreenEffect() {}
    virtual bool updateMain();

    bool isSea() const { return kind <= KIND_SEA_B; }
    bool isHalfAsWide() const               // the picture, for a piece of the same size
    {
        return kind == KIND_HAZE || kind == KIND_TREE_A || kind == KIND_TREE_B || kind == KIND_THUNDERCLOUD ||
               kind == KIND_THUNDERCLOUD_B;
    }

    void updateTexture();
    void updateSway();
    void keepStill();
    void followCameraY();
    void followCameraX();
    void readLargeOffset(u32 settings);
    void readOffset(u32 settings);
    void readSway(u32 settings);

    static bool loadThundercloudB();
    static bool loadThundercloudA();
    static bool loadTreeB();
    static bool loadTreeA();
    static bool loadSparkC();
    static bool loadSparkB();
    static bool loadSparkA();
    static bool loadSnowC();
    static bool loadSnowB();
    static bool loadSnowA();
    static bool loadSeaB();
    static bool loadSeaA();
    static bool loadCloud();
    static bool loadHaze();
    static Object* constructThundercloudB();
    static Object* constructThundercloudA();
    static Object* constructTreeB();
    static Object* constructTreeA();
    static Object* constructSparkC();
    static Object* constructSparkB();
    static Object* constructSparkA();
    static Object* constructSnowC();
    static Object* constructSnowB();
    static Object* constructSnowA();
    static Object* constructSeaB();
    static Object* constructSeaA();
    static Object* constructCloud();
    static Object* constructHaze();

    static u16 count;                       // how many the area has

    static StateFunction updateFunctions[KIND_COUNT];
    static const s32 polygonIDs[3];
    static const fx16 pieceWidths[KIND_COUNT];
    static const fx16 pieceHeights[KIND_COUNT];
    static const s16 rows[KIND_COUNT];
    static const s16 columns[KIND_COUNT];
    static const u16 alphas[KIND_COUNT];

    static const ActorProfile hazeProfile;
    static const ActorProfile cloudProfile;
    static const ActorProfile seaAProfile;
    static const ActorProfile seaBProfile;
    static const ActorProfile snowAProfile;
    static const ActorProfile snowBProfile;
    static const ActorProfile snowCProfile;
    static const ActorProfile sparkAProfile;
    static const ActorProfile sparkBProfile;
    static const ActorProfile sparkCProfile;
    static const ActorProfile treeAProfile;
    static const ActorProfile treeBProfile;
    static const ActorProfile thundercloudAProfile;
    static const ActorProfile thundercloudBProfile;
};
CHECK_SIZEOF(ScreenEffect, 0x484);
