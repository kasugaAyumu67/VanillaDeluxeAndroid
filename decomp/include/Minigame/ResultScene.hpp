#pragma once

#include "Entity/Process.hpp"
#include "Graphics/Particle.hpp"
#include "Minigame/Camera.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/TouchSprite.hpp"

namespace Minigame {

// Gray and without effect unless this console's player is the chooser.
class TryAgainButton : public SlidingSprite {
public:
    s32 unk40;
    s32 usable;

    TryAgainButton();
    virtual ~TryAgainButton();
    virtual void draw();

    void setup();
    bool isPressed(s32 console);
};
CHECK_SIZEOF(TryAgainButton, 0x48);

class ChangeGameButton : public SlidingSprite {
public:
    s32 unk40;
    s32 usable;

    ChangeGameButton();
    virtual ~ChangeGameButton();
    virtual void draw();

    void setup();
    bool isPressed(s32 console);
};
CHECK_SIZEOF(ChangeGameButton, 0x48);

// A player's plate with the points of the match and those of the last game, on both screens.
class ResultPlate : public SlidingSprite {
public:
    enum Screens { NOWHERE, ON_TOP, ON_BOTTOM };
    enum RankPosition { RANK_LEFT, RANK_ABOVE_WINNER, RANK_ABOVE };

    Vec2 destination;
    s32 player;
    s32 screen;                         // Screens
    s32 showRank;
    s32 showRoundPoints;
    s32 points;
    s32 roundPoints;                    // those that aren't counted yet
    s32 rank;                           // 0 is the first
    s32 rankPosition;                   // RankPosition
    s32 blinking;                       // this console's player
    s32 blinkTimer;
    u32 countSound;                     // Sound::runSound
    bool nobodyWon;

    ResultPlate();
    virtual ~ResultPlate();
    virtual void draw();

    // order: the players from the top to the bottom.
    void setup(s32 player, s32 rank, s32 points, s32 roundPoints, const u8* order, bool nobodyWon);
    void countPoint();
    void slideToMiddle();
    void slideOut();
    void slideToRank();                 // a little to the right for each place
    void slideIn(const u8* order);
    bool isThere() const;
    void updateRank(const u8* order);
    void show(s16 y, s32 screen, s32 rankPosition);     // in the middle
};
CHECK_SIZEOF(ResultPlate, 0x7C);

// "Victory" or "Defeat", on BG3 of one of the screens.
class ResultPicture : public FrameHook {
public:
    MtxFx22 matrix;
    s32 centerX;
    s32 centerY;
    s32 x;
    s32 y;
    s32 subScreen;
    fx32 scale;                         // how far its pixels are apart: small when it is large
    fx32 scaleSpeed;
    bool shrinking;                     // the scale

    virtual bool commitFrame();

    bool setup(const MtxFx22* matrix, s32 centerX, s32 centerY, s32 x, s32 y, s32 subScreen);
    void animate();
};
CHECK_SIZEOF(ResultPicture, 0x34);

// After each game: the points and the ranking, at the end of a match who won.
class ResultScene : public Scene {
public:
    enum Step {
        FADE_IN,
        PLATES_COMING,
        WAIT_ROUND_POINTS,
        SHOW_ROUND_POINTS,
        COUNT_POINTS,
        POINTS_COUNTED,
        WAIT_TOUCH,
        RANKING,
        PLATES_TO_RANKS,
        WAIT_TOUCH_AFTER_RANKING,
        MUSIC_FADING,
        CLOSING,                        // for the final results
        OPENING,
        SHOW_PLAYERS,
        SHOW_PICTURE,
        END
    };

    enum RankingStep { PLATES_LEAVING, WAIT_BANNER, CHANGE_BANNER, WAIT_PLATES, PLATES_RETURNING, RANKING_DONE };
    enum Banner { RESULTS, TOTAL_POINTS, FINAL_RESULTS };

    u8 unk64[0x78];
    Camera camera;                      // for the particles
    ResultPlate plates[4];              // by player
    TryAgainButton tryAgainButton;
    ChangeGameButton changeGameButton;
    Particle::Handler particles;
    MtxFx22 pictureMatrix;              // from here on for the picture of those who lost: it falls and bounces
    u8 unkC28[4];
    u8 unkC2C[8];
    fx32 pictureX;
    fx32 pictureY;
    fx32 pictureEndX;
    fx32 pictureEndY;
    fx32 pictureSpeed;
    fx32 pictureMaxSpeed;               // 0: it lies still
    s32 pictureOnSubScreen;
    s32 unusedTimer;
    s32 pictureTop;                     // pixels
    s32 touchSignTimer;
    s32 touchSignY;                     // 0: there is none
    u32 emitterIDs[2];
    u16 timer;
    s16 bannerY;
    u16 rankingTimer;
    u8 playerCount;
    u8 step;                            // Step
    u8 ready;                           // this player touched the sign
    u8 leaving;
    u8 touchTimer;
    u8 current;                         // place in the order, from the last on
    u8 sharedWins;                      // how many are first together with the first
    u8 loserCount;
    u8 lastPlace;                       // of playerPlaces, before it was made 3
    u8 rankingStep;                     // RankingStep
    u8 banner;                          // Banner
    u8 unkC79;
    u8 matchOver;                       // someone has POINTS_TO_WIN in Free Play
    s8 mainMusicStarted;                // -1 until the final picture is there
    u8 chooser;                         // who chooses the next game in Free Play
    u8 unkC7D[12];
    u8 order[4];                        // the players, first those with the best place, later with the most points
    u8 unkC8D[4];
    u8 unkC91[4];                       // positions, by player: nothing uses them
    u8 unkC95[4];
    u8 unkC99[11];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~ResultScene();

    void updatePicture();
    void loadPicture();
    void chooseChooser();               // one of the last
    bool updateRanking();               // true: it's done
    void sortByPoints();                // and gives the players their places in the match
    void sortByPlaces();
    void drawChooser();
    void drawRank();
    void drawBanner();
    void drawTouch();
    void drawTouchSign();
    void drawMissingPoints();

    bool isAnyTouched() const;
    bool updateTimer();
    void updateMatchEnd();
    void runEmitters();
};
CHECK_SIZEOF(ResultScene, 0xCA4);

Object* createResultScene();
extern ObjectProfile resultSceneProfile;

extern ResultPicture resultPicture;
extern s32 unusedResults[4];
void clearUnusedResults();

}
