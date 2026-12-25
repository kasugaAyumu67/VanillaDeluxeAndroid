#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/CannonPipe.hpp"

class Bellows;
class Cork;

// An upright pipe that swells: thicker in its middle, longer and more red.
class SwellingPipe : public CannonPipe {
public:
    fx32 swelling;                          // pixels its middle is thicker, to each side
    fx16 stretch;

    void render(const Vec3& position);
    fx32 setSwelling(fx32 swelling);        // returns how high it is without its mouth

private:
    struct Ring {                           // where one part ends and the next one begins
        fx16 y;
        fx16 radius;
    };

    void draw(fx32 swelling) const;
    u16 getColor(fx32 swelling) const;
    inline Ring getRing(s32 part, fx32 swelling) const;
    inline void drawPart(const Ring& from, const Ring& to, fx32 textureFrom, fx32 textureTo, u32 texture, bool first) const;
};
CHECK_SIZEOF(SwellingPipe, 0x38);

// A pipe with a cork in it and bellows next to it. Pumped full enough it shoots the cork off: then it leads to another
// place. Object 0xCC.
class BellowsPipe : public StageEntity {
public:
    typedef bool (BellowsPipe::*StateFunction)(void* arg);

    enum Setting {
        SETTING_ENTRANCE = 0xF,             // where it leads to
        SETTING_BELLOWS_X = 0x1F0,          // tiles to them, signed
        SETTING_BELLOWS_Y = 0x1F000,
        SETTING_AREA = 0xF00000
    };

    SwellingPipe pipe;
    Collider collider;
    StateFunction updateFunction;
    Cork* cork;
    Bellows* bellows;
    Player* player;                         // who goes in
    fx32 pumpSpeed;
    fx32 swelling;
    s8 updateStep;
    u8 pumpTimer;
    u8 playerID;
    u8 targetEntrance;
    u8 targetArea;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~BellowsPipe() {}
    virtual bool updateMain();

    bool openState(void* arg);
    bool shootState(void* arg);
    bool pumpState(void* arg);
    bool waitState(void* arg);
    bool findPlayer();
    bool updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BellowsPipe, 0x4BC);

inline bool isSet(const BellowsPipe::StateFunction& function) { return *(const u32*)&function != 0; }
