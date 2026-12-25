#pragma once

#include "Entity/Object.hpp"
#include "Entity/Process.hpp"
#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

// What the upper screen shows during a game of Mario vs. Luigi: each player's stars and lives, and after a game the
// wins. It also finds out who has won.
class VSStatus : public Object {
public:
    enum { NO_WINNER = -1 };

    struct Position {               // pixels
        s16 x;
        s16 y;

        Position();
        ~Position() {}
    };

    class PlayerInfo {
    public:
        u8 stars;
        u8 oldStars;                // of the frame before
        u8 playerID;
        u8 character;

        PlayerInfo();
        ~PlayerInfo();
        void create(u8 playerID);
        void update();
        void endUpdate();
    };

    // Up to five small stars. With more than that to win, a large one stands for the first five.
    class StarCounter {
    public:
        typedef BOOL (StarCounter::*EnterFunction)();
        typedef void (StarCounter::*Function)(const PlayerInfo& player, s32 winner);

        enum State {
            SHOWN,
            LOST_HIDDEN,            // the lost stars blink
            LOST_VISIBLE,
            GATHERING,              // the small stars run into one, to become the large one or because it is lost
            SPREADING,              // and out of it again
            STATE_COUNT
        };

        struct StateFunctions {
            EnterFunction enter;
            Function update;
        };

        enum { SMALL_COUNT = 5 };   // and what the large one stands for

        Function updateFunction;
        s32 largeCount;             // 0 or 1: the large star
        Position positions[2][SMALL_COUNT];         // of the small stars, by largeCount
        Vec2 scales[1 + SMALL_COUNT];               // in the order they are drawn: the large one first if it is there
        s16 offsets[SMALL_COUNT];   // of the small ones, x in pixels
        s16 speeds[SMALL_COUNT];
        s16 timer;
        u8 visibleMask;             // bits, the small ones
        u8 lostCount;
        u8 firstLost;
        u8 blinks;                  // left
        u8 count;                   // of all stars, as shown
        u8 unk97;
        u8 unk98;
        u8 pulsingMask;             // bits, like the scales
        u16 angles[1 + SMALL_COUNT];

        StarCounter();
        ~StarCounter();
        void create(const PlayerInfo& player);
        void update(const PlayerInfo& player, s32 winner);
        void render(const PlayerInfo& player);

        void setState(s32 state);
        BOOL enterShown();
        void updateShown(const PlayerInfo& player, s32 winner);
        BOOL enterLostHidden();
        void updateLostHidden(const PlayerInfo& player, s32 winner);
        BOOL enterLostVisible();
        void updateLostVisible(const PlayerInfo& player, s32 winner);
        BOOL enterGathering();
        void updateGathering(const PlayerInfo& player, s32 winner);
        BOOL enterSpreading();
        void updateSpreading(const PlayerInfo& player, s32 winner);

        void resetScales();
        void startPulsing();        // one after the other, when a single star is missing
        void clearOffsets();
        void moveStars();

        static StateFunctions states[STATE_COUNT];
        static const s32 objects[2][1 + 2 * SMALL_COUNT];       // by Character: large, small alone, with it
        static GXOamAttr* smallPicture;
        static GXOamAttr* largePicture;
        static GXOamAttr smallStar[];
        static GXOamAttr largeStar[];
    };
    CHECK_SIZEOF(StarCounter, 0xA8);

    // A head for each life. Nothing with endless lives.
    class LivesCounter {
    public:
        typedef BOOL (LivesCounter::*EnterFunction)();
        typedef void (LivesCounter::*Function)(const PlayerInfo& player);

        enum State {
            SHOWN,
            LOST_HIDDEN,            // the lost one blinks
            LOST_VISIBLE,
            REMOVED,
            LAST_HIDDEN,            // the last one blinks all the time
            LAST_VISIBLE,
            STATE_COUNT
        };

        struct StateFunctions {
            EnterFunction enter;
            Function update;
        };

        struct Layout {
            GXOamAttr* picture;
            s32 objects[5];
        };

        Function updateFunction;
        s16 timer;
        u8 visibleMask;             // bits
        u8 count;
        u8 blinks;                  // left

        LivesCounter();
        ~LivesCounter();
        void create(const PlayerInfo& player);
        void update(const PlayerInfo& player);
        void render(const PlayerInfo& player);

        void setState(s32 state);
        void updateShown(const PlayerInfo& player);
        BOOL enterLostHidden();
        void updateLostHidden(const PlayerInfo& player);
        BOOL enterLostVisible();
        void updateLostVisible(const PlayerInfo& player);
        BOOL enterRemoved();
        void updateRemoved(const PlayerInfo& player);
        BOOL enterLastHidden();
        void updateLastHidden(const PlayerInfo& player);
        BOOL enterLastVisible();
        void updateLastVisible(const PlayerInfo& player);

        void hideLast();
        void showLast();

        static StateFunctions states[STATE_COUNT];
        static Layout layouts[2];   // by Character
        static GXOamAttr marioHead[];
        static GXOamAttr luigiHead[];
    };
    CHECK_SIZEOF(LivesCounter, 0x10);

    // A panel with the name and a coin for each won game. A new one shrinks to its size and blinks.
    class WinCounter {
    public:
        typedef BOOL (WinCounter::*EnterFunction)(const PlayerInfo& player);
        typedef void (WinCounter::*Function)(const PlayerInfo& player);

        enum State {
            IDLE,
            SHOWN,
            NEW_SHRINKING,
            NEW_VISIBLE,
            NEW_HIDDEN,
            HIDDEN,
            STATE_COUNT
        };

        struct StateFunctions {
            EnterFunction enter;
            Function update;
        };

        enum { COIN_COUNT = 3 };
        enum { NO_NEW_WIN = 0xFF };

        struct Layout {
            s32 panelObject;
            GXOamAttr* panelPicture;
            s32 nameObject;
            GXOamAttr* namePicture;
            s32 coinObjects[COIN_COUNT][COIN_COUNT];            // by the number of wins that the match needs
            GXOamAttr* coinPicture;
        };

        Function updateFunction;
        Vec2 scale;                 // of the new one
        s16 timer;
        u8 visibleMask;             // bits
        bool shown;
        u8 newWin;                  // its number
        u8 wins;                    // before this game
        u8 blinks;                  // left

        WinCounter();
        ~WinCounter();
        void create(const PlayerInfo& player);
        void update(const PlayerInfo& player);
        void render(const PlayerInfo& player);
        void show(const PlayerInfo& player);
        void hide(const PlayerInfo& player);

        void setState(s32 state, const PlayerInfo& player);
        BOOL enterShown(const PlayerInfo& player);
        void updateShown(const PlayerInfo& player);
        BOOL enterNewShrinking(const PlayerInfo& player);
        void updateNewShrinking(const PlayerInfo& player);
        BOOL enterNewVisible(const PlayerInfo& player);
        void updateNewVisible(const PlayerInfo& player);
        BOOL enterNewHidden(const PlayerInfo& player);
        void updateNewHidden(const PlayerInfo& player);
        BOOL enterHidden(const PlayerInfo& player);

        static StateFunctions states[STATE_COUNT];
        static Layout layouts[2];   // by Character
        static GXOamAttr marioPanel[];
        static GXOamAttr luigiPanel[];
        static GXOamAttr marioName[];
        static GXOamAttr luigiName[];
        static GXOamAttr marioCoin[];
        static GXOamAttr luigiCoin[];
    };
    CHECK_SIZEOF(WinCounter, 0x1C);

    class PlayerStatus {
    public:
        PlayerInfo info;
        StarCounter stars;
        LivesCounter lives;
        WinCounter wins;

        PlayerStatus();
        ~PlayerStatus();
        void create(u8 playerID);
        void update(s32 winner);
        void render();
        void showWins();
        void hideWins();
    };
    CHECK_SIZEOF(PlayerStatus, 0xD8);

    PlayerStatus players[2];
    s32 winner;                     // player, or NO_WINNER
    u8 wasLosingLife[2];            // BOOL, the frame before

    VSStatus();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VSStatus();

    void updateWinner();
    s32 findWinner(s32 stars1, s32 stars2);             // when both would have won or lost
    BOOL hasLostLastLife(s32 playerID);

    static void showWins();         // the object may be gone
    static void hideWins();
    static BOOL isLosingLife(s32 playerID);

    static Object* construct();
    static ObjectProfile profile;
    static VSStatus* instance;
};
CHECK_SIZEOF(VSStatus, 0x214);

inline bool isSet(const VSStatus::StarCounter::EnterFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const VSStatus::StarCounter::Function& function) { return *(const u32*)&function != 0; }
inline bool isSet(const VSStatus::LivesCounter::EnterFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const VSStatus::LivesCounter::Function& function) { return *(const u32*)&function != 0; }
inline bool isSet(const VSStatus::WinCounter::EnterFunction& function) { return *(const u32*)&function != 0; }
inline bool isSet(const VSStatus::WinCounter::Function& function) { return *(const u32*)&function != 0; }
