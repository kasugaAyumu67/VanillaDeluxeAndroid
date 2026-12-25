#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/TextureHelper.hpp"

// The post, one textured square from the ground up.
class ChainChompLogRenderer {
public:
    Texture texture;
    TextureInfo texInfo;

    void render(const Vec3& position, fx32 height);
    void create();
    bool prepareTexture();
    static void loadTexture();
};
CHECK_SIZEOF(ChainChompLogRenderer, 0x10);

// The wooden post that a Chain Chomp is tied to: object 0x2C. A ground pound drives it a tile into the ground, Mega Mario's
// all of it; the third one sets the Chain Chomp free. How deep it is stays in ObjectMemory.
class ChainChompLog : public StageEntity {
public:
    typedef bool (ChainChompLog::*StateFunction)();

    enum Setting { SETTING_CHAIN_CHOMPS = 0xF };        // how many: at most CHAIN_CHOMP_MAX

    enum State { INACTIVE, ACTIVE, DESTROYED };
    enum GroundPoundType { NO_GROUND_POUND_HIT, NORMAL_GROUND_POUND, MEGA_GROUND_POUND };
    enum DamageType { DAMAGE_NORMAL, DAMAGE_MEGA };

    enum {
        CHAIN_CHOMP_MAX = 1,
        GROUND_POUNDS = 3,
        MEMORY_DAMAGE = 0xF                             // the part of ObjectMemory's number that is damageLevel
    };

    Collider collider;
    ChainChompLogRenderer log;
    u32 chainChompGUIDs[CHAIN_CHOMP_MAX];
    u32 chainChompCount;
    StateFunction updateFunction;
    fx32 currentHeight;
    fx32 targetHeight;
    s8 updateStep;
    u8 damageLevel;                                     // how many ground pounds it got
    u8 activeState;                                     // State
    u8 damageType;                                      // DamageType

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~ChainChompLog();
    virtual bool updateMain();

    bool poundedState();
    bool mainState();
    void updateColliderRect();
    GroundPoundType checkPlayerGroundPounding() const;
    void releaseChainChomps();
    void despawnChainChomps();
    void spawnChainChomps(u32 count);

    void updateState();
    bool switchState(StateFunction function);

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(ChainChompLog, 0x48C);

inline bool isSet(const ChainChompLog::StateFunction& function) { return *(const u32*)&function != 0; }
