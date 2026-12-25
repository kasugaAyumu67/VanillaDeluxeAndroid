#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Runs a Toad House: object 0x86. In the one with enemies nobody sees Toadsworth.
class Toadsworth : public StageEntity3DAnm {
public:
    enum { CARD_COUNT = 6 };

    typedef bool (Toadsworth::*StateFunction)();

    enum House {                    // the settings
        HOUSE_CARDS,                // green: a game with cards for 1-Ups
        HOUSE_ENEMIES,              // Hammer Bros and such have to be beaten
        HOUSE_ROULETTE,             // red: an item that keeps changing
        HOUSE_ITEM,                 // yellow: a mega mushroom
        HOUSE_PICTURES              // blue: pictures for the bottom screen
    };

    enum Animation {
        ANIMATION_STAND,
        ANIMATION_MAGIC
    };

    enum IntroStep {
        INTRO_WAIT,
        INTRO_MAGIC,
        INTRO_SHOWN,                // the cards go into their blocks, or the block comes down
        INTRO_HIDDEN,               // for the cards only from here on
        INTRO_GATHER,
        INTRO_MIX
    };

    enum SpawnStep { SPAWN_NOTHING, SPAWN_BEGUN, SPAWN_DONE };

    enum Card {                     // object 0x20: the lowest bits of its settings
        CARD_ONE_UP = 1,
        CARD_THREE_UP,
        CARD_DOUBLE,
        CARD_BOWSER,
        PRIZE_MUSHROOM,             // cards that are won at once
        PRIZE_FLOWER,
        PRIZE_BLUE_SHELL,
        PRIZE_MINI_MUSHROOM,
        PRIZE_MEGA_MUSHROOM
    };

    enum CardSetting {              // and the others
        CARD_HIDES = 0x20,          // it flies to its block
        CARD_IS_PRIZE = 0x30,
        CARD_BLOCK_SHIFT = 8
    };

    const StateFunction* updateFunction;
    Vec3 wandPosition;
    fx32 cardX[CARD_COUNT];         // where each card belongs
    fx32 cardY[CARD_COUNT];
    u32 unk500;                     // a bit for each block that was hit; for a prize or a picture only: it was taken
    u32 magicEmitter;
    u16 introStep;                  // IntroStep
    u16 timer;
    u16 nextCard;                   // to come out or to go into its block
    u16 spawnStep;                  // SpawnStep
    u16 unk510;
    bool playsSpecialMusic;
    bool leaving;
    u8 cardsShown;                  // a bit for each card that lies open
    bool cardsResolved;             // the game is over: open cards give what they show
    bool gameOver;                  // Bowser's card was found or it is the only one left
    bool bowserCardMoves;           // it would have been the first card: a 1-Up came instead, and it goes to another block
    bool doubleCardMoves;           // the same
    u8 doubled;                     // the card that doubles the others was found
    u8 threeUpBlock;                // the blocks with the special cards
    u8 bowserBlock;
    u8 doubleBlock;
    u8 nextHiddenCard;              // counts up: the one before it goes into its block now
    u8 cardsHidden;                 // a bit for each card that is in its block
    bool blocksGather;              // the blocks fly to the middle
    bool blocksMixed;               // and back
    bool gameBegins;
    u8 house;                       // House
    s8 updateStep;                  // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual bool onPrepareResources();
    virtual ~Toadsworth();
    virtual void postRender3D();

    void showModel();               // inline
    void runMagic();                // while he waves his wand
    u8 getFreeBlock(u8 usedBlocks); // one of the others by chance; a bit for each
    void spawnBlock();
    void spawnCard();

    bool updateState();
    bool switchState(const StateFunction& function);
    bool enemiesBeatenState();
    bool enemiesState();
    bool picturesState();
    bool prizeState();              // until the block is hit
    bool prizeIntroState();
    bool leaveState();              // as soon as nothing is left to take
    bool resolveState();            // the cards give what they show
    bool cardGameState();
    bool cardIntroState();

    static bool loadResources();
    static Object* construct();

    static const StateFunction cardIntroFunction;
    static const StateFunction enemiesBeatenFunction;
    static const StateFunction enemiesFunction;
    static const StateFunction picturesFunction;
    static const StateFunction prizeFunction;
    static const StateFunction prizeIntroFunction;
    static const StateFunction leaveFunction;
    static const StateFunction resolveFunction;
    static const StateFunction cardGameFunction;
    static const s32 cards[CARD_COUNT];         // Card: those he shows at first
    static const ActorProfile profile;
};
CHECK_SIZEOF(Toadsworth, 0x524);
