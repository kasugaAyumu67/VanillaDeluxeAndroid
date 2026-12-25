#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/Sound.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

#define DUEL_SLINGS 2
#define DUEL_SHOTS 48
#define DUEL_LAKITUS 10
#define DUEL_ITEMS 8
#define DUEL_BLASTS 10
#define DUEL_POPUPS 10
#define DUEL_SPARKLES 64
#define DUEL_STARS 64
#define DUEL_DEBRIS 40

#define DUEL_SCREEN_GAP 32              // pixels
#define DUEL_RIVER_Y (-DUEL_SCREEN_GAP / 2)
#define DUEL_BAND_SIZE 0x6000           // bytes: a screen of 32 x 24 tiles
#define DUEL_BONUS_POINTS 1000          // for a star
#define DUEL_LATE_SECONDS 30            // from then on the Lakitus are faster
#define DUEL_LAST_SECONDS 20

// From the view of one player to that of the other.
#define DUEL_TURN_X(x) (0x100 - (x))
#define DUEL_TURN_Y(y) (-((y) + DUEL_SCREEN_GAP))

// ov129, object 369: Lakitu Launch 1-on-1. Two walls with a sling face each other across a river, and both players shoot at
// the Lakitus between them. The two screens are one tall picture (see ScreenPicture.hpp) as the first player sees it: that
// sling is on the lower screen. The other console shows everything turned around, so both have their own one below.
class VersusLakituDuel : public VersusGame {
public:
    typedef void (VersusLakituDuel::*Function)(s32 index);

    enum State { PREPARE, PLAY, TIME_UP };

    enum ShotState {
        SHOT_WAITS,                     // in the sling
        SHOT_PULLED,
        SHOT_FLIES,
        SHOT_GONE,
        SHOT_STATE_COUNT
    };

    enum LakituKind {                   // how it flies
        LAKITU_NEW,                     // chooses one of the others
        LAKITU_TO_AND_FRO,
        LAKITU_CIRCLES,
        LAKITU_WAVE,                    // across the screen, up and down
        LAKITU_KIND_COUNT
    };

    enum LakituState {
        LAKITU_STARTS,
        LAKITU_MOVES,
        LAKITU_TURNS,                   // to and fro: waits at the edge
        LAKITU_LEAVES,                  // to and fro
        LAKITU_DONE = 2                 // the others: leaves
    };

    enum ItemState {
        ITEM_NEW,
        ITEM_CARRIED,
        ITEM_FALLS,                     // to one of the players, for 1000 points
        ITEM_STATE_COUNT
    };

    enum ShadowState { ON_GROUND, ON_WALL, SHADOW_STATE_COUNT };        // the wall is closer to the Lakitus
    enum ShadowScaling { SCALING_OFF, SCALING_DOWN, SCALING_UP, SCALING_DONE };

    enum { NO_ITEM = 0xFF, NO_SHADOW = 0xFF };

    struct Popup {                      // the points for a hit
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 number;
        u16 timer;                      // 0: not used
        u8 player;
    };
    CHECK_SIZEOF(Popup, 0x14);

    struct Shot {
        fx32 x;
        fx32 y;
        fx32 speedX;                    // these two aren't used
        fx32 speedY;
        fx32 grabX;                     // from the ball to the stylus
        fx32 grabY;
        fx32 bandX;                     // where the rubber band was drawn to
        fx32 bandY;
        fx32 speed;
        fx32 friction;
        fx32 scale;                     // goes up: it gets smaller
        u32 soundID;
        s32 pull;                       // how far it is pulled, in pixels
        u16 angle;
        u16 unk36;
        u8 used;
        u8 state;                       // ShotState
        u8 visible;
        u8 hits;                        // the more, the more points for the next one
        u8 player;
        u8 collided;                    // with another shot
    };
    CHECK_SIZEOF(Shot, 0x40);

    struct Blast {                      // a Lakitu that was hit
        fx32 x;
        fx32 y;
        u16 timer;
        u16 points;
        u8 used;
        u8 frame;
        u8 visible;
        u8 player;
        s32 unk10;
    };
    CHECK_SIZEOF(Blast, 0x14);

    struct Lakitu {
        fx32 x;
        fx32 y;
        fx32 speed;
        s32 unkC;
        fx32 radius;                    // of the circle or the wave
        fx32 centerY;
        u32 soundID;
        u16 timer;
        u16 angle;
        s16 angleSpeed;
        u8 used;
        u8 visible;
        u8 kind;                        // LakituKind
        u8 state;                       // LakituState
        u8 toRight;
        u8 turns;                       // that are left
        u8 item;                        // in items[]
        u8 shadow;                      // in shadows[]
    };
    CHECK_SIZEOF(Lakitu, 0x2C);

    struct Item {                       // a star
        fx32 x;
        fx32 y;
        fx32 speed;
        fx32 startX;
        fx32 startY;
        u16 timer;
        u16 unk16;
        u8 used;
        u8 visible;
        u8 state;                       // ItemState
        u8 lakitu;
    };
    CHECK_SIZEOF(Item, 0x1C);

    struct Shadow {
        fx32 x;
        fx32 y;
        fx32 scale;                     // on the ground it is smaller
        u8 used;
        u8 state;                       // ShadowState
        u8 lakitu;
        u8 visible;
        u8 scaling;                     // ShadowScaling
    };
    CHECK_SIZEOF(Shadow, 0x14);

    struct Sparkle {                    // of a falling star
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 timer;
        u16 unkE;
        u8 used;
        u8 blue;
        u8 visible;
        u8 step;
    };
    CHECK_SIZEOF(Sparkle, 0x14);

    struct Star {                       // of two shots that hit each other
        fx32 x;
        fx32 y;
        fx32 speed;
        u16 timer;
        u16 angle;
        u8 used;
        u8 visible;
        u8 picture;
        u8 step;
    };
    CHECK_SIZEOF(Star, 0x14);

    struct Debris {                     // small stars, when a star has reached a player
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 unk10;
        u16 timer;
        u8 used;
        u8 visible;
        u8 step;
        u8 fallsUp;                     // down for the player on the other side
    };
    CHECK_SIZEOF(Debris, 0x18);

    Popup popups[DUEL_POPUPS];
    Shot shots[DUEL_SHOTS];
    Blast blasts[DUEL_BLASTS];
    Lakitu lakitus[DUEL_LAKITUS];
    Item items[DUEL_ITEMS];
    Shadow shadows[DUEL_LAKITUS];
    Sparkle sparkles[DUEL_SPARKLES];
    Star stars[DUEL_STARS];
    fx32 riverX;
    fx32 riverSpeed;
    Debris debris[DUEL_DEBRIS];
    VersusScoreboard scoreboard;
    s32 state;                          // State
    s32 lineError;                      // while a rubber band is drawn
    u16 endTimer;
    u16 reloadTimers[DUEL_SLINGS];      // 0: nothing to load
    u16 firstShotLoaded;
    u16 lakituTimer;                    // until the next one
    u8 loadedShots[DUEL_SLINGS];        // the number + 1 of the shot in the sling, or 0
    u8 seconds;
    u8 frames;                          // of the second
    u8 clockVisible;
    u8 clockRunning;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusLakituDuel() {}
    virtual void restart(s32 step);

    void addDebris(s32 item);
    void drawDebris();
    void updateDebris();
    void clearDebris();

    void addStars(s32 shot, s32 otherShot);
    void drawStars();
    void updateStars();
    void clearStars();

    void addSparkle(s32 item);
    void drawSparkles();
    void updateSparkles();
    void clearSparkles();

    void scaleShadow(s32 index);
    void checkGround(s32 index);        // below a shadow
    void updateShadowOnWall(s32 index);
    void updateShadowOnGround(s32 index);
    void drawShadows();
    void updateShadows();
    s32 addShadow(s32 lakitu);          // its number or NO_SHADOW
    void clearShadows();

    void updateRiver();
    void startRiver();

    void updateItemFalling(s32 index);
    void updateItemCarried(s32 index);
    void updateItemNew(s32 index);
    void dropItem(s32 lakitu, s32 item);
    void removeItem(s32 lakitu, s32 item);
    void drawItems();
    void updateItems();
    s32 addItem(s32 lakitu);            // its number or NO_ITEM
    void clearItems();

    void drawClock();
    void updateClock();
    void startClock();
    void resetClock();

    void endWave(s32 index);
    void updateWave(s32 index);
    void startWave(s32 index);
    void updateWaveKind(s32 index);
    void leaveCircle(s32 index);
    void updateCircle(s32 index);
    void startCircle(s32 index);
    void updateCircleKind(s32 index);
    void leaveToAndFro(s32 index);
    void turnToAndFro(s32 index);
    void updateToAndFro(s32 index);
    void startToAndFro(s32 index);
    void updateToAndFroKind(s32 index);
    void chooseKind(s32 index);
    void checkHit(s32 index);
    void drawLakitus();
    void updateLakitus();
    void addLakitus();
    void clearLakitus();

    void drawBlasts();
    void updateBlasts();
    void addBlast(fx32 x, fx32 y, s32 player, s32 points);

    void checkTimeUp();

    void drawPopups();
    void updatePopups();
    void addPopup(fx32 x, fx32 y, s32 number, u8 player);

    void checkSling(s32 player);        // empty once the shot has left it
    void drawBandDot(s32 x, s32 y, s32 color, s32 player);
    void drawBandOf(s32 shot);          // if it is in a sling
    void drawBand(s32 shot);

    void clearShots();
    void drawShots();
    void updateShots();
    void updateShotWaiting(s32 index);
    void updateShotPulled(s32 index);
    void updateShotFlying(s32 index);
    void removeShot(s32 index);
    void checkCollision(s32 index);     // with other shots
    void loadSlings();

    void reset();
    void setupScoreboard();

    static Object* create();

    static const Function shadowFunctions[SHADOW_STATE_COUNT];
    static const Function waveFunctions[];
    static const Function itemFunctions[ITEM_STATE_COUNT];
    static const Function circleFunctions[];
    static const Function lakituFunctions[LAKITU_KIND_COUNT];
    static const Function toAndFroFunctions[];
    static const Function shotFunctions[SHOT_STATE_COUNT];

private:
    // At a place as the first player sees it.
    static void getScreenPosition(fx32 x, fx32 y, s32& screenX, s32& screenY)
    {
        screenX = x >> 12;
        screenY = y >> 12;
        if (Net::localAid != 0) {
            screenX = DUEL_TURN_X(screenX);
            screenY = DUEL_TURN_Y(screenY);
        }
    }

    static void draw(const GXOamAttr* picture, fx32 x, fx32 y)
    {
        s32 screenX, screenY;
        getScreenPosition(x, y, screenX, screenY);
        drawPictureOnBoth(picture, screenX, screenY, -1, -1);
    }

    void hideShadow(s32 index)
    {
        shadows[index].used = false;
        shadows[index].visible = false;
    }

    void hideLakitu(s32 index)
    {
        lakitus[index].used = false;
        lakitus[index].visible = false;
        hideShadow(lakitus[index].shadow);
    }

    static void moveInCircle(Lakitu& lakitu);
    static void* getBandTiles(bool own) { return own ? G2S_GetBG2CharPtr() : G2_GetBG2CharPtr(); }

    static void clearBand(s32 player)
    {
        MI_CpuClear16(getBandTiles(Net::localAid == 0 ? player == 0 : player != 0), DUEL_BAND_SIZE);
    }

    void playStarSound(s32 index);      // for as long as a Lakitu carries one
};
CHECK_SIZEOF(VersusLakituDuel, 0x208C);

inline void VersusLakituDuel::moveInCircle(Lakitu& lakitu)
{
    lakitu.angle += lakitu.angleSpeed;
    lakitu.x = FX_Mul(FX_Cos(lakitu.angle), lakitu.radius) + FX32(128);
    lakitu.y = lakitu.centerY + (FX_Mul(FX_Sin(lakitu.angle), lakitu.radius) * 3 >> 2);
}

inline void VersusLakituDuel::playStarSound(s32 index)
{
    Lakitu& lakitu = lakitus[index];
    if (lakitu.item != NO_ITEM) {
        lakitu.soundID = Sound::runSound(lakitu.soundID, Sound::SFX_ARCHIVE, Sound::SFX_VS_JUGEM_STAR_MOVE_LV,
                                         Sound::SET_PAN, 0, 0, Sound::getPan(lakitu.x), 0);
    }
}

extern GameProfile versusLakituDuelProfile;

}
