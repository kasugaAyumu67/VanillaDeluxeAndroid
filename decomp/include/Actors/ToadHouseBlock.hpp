#pragma once

#include "Actors/HitBlock.hpp"
#include "Actors/Toadsworth.hpp"
#include "Nitro/Gx.hpp"

// The blocks in a Toad House: object 0x108. The level has those with cards and pictures, Toadsworth lets the others come down.
class ToadHouseBlock : public HitBlockBase {
public:
    typedef bool (ToadHouseBlock::*StateFunction)();

    enum Kind {
        KIND_CARD,                          // one of six, the card in it is told by its number
        KIND_ROULETTE,                      // what it has when it is hit
        KIND_ITEM,                          // always a mega mushroom
        KIND_PICTURE                        // for the bottom screen; it costs Star Coins until it was bought
    };

    enum Setting {
        SETTING_NUMBER = 0xF,
        SETTING_HALF_TILE = 0x10,           // farther to the right
        SETTING_KIND_SHIFT = 16,
        SETTING_PICTURE = 0x10000000        // KIND_PICTURE
    };

    enum Picture {                          // of Item::prizePictures
        PICTURE_ROULETTE = 10,              // over the item
        PICTURE_ROULETTE_USED,
        PICTURE_ITEM_USED = PICTURE_ROULETTE_USED,
        PICTURE_ITEM,                       // four, by AnimatedTiles::questionBlockFrame
        PICTURE_NOT_AVAILABLE = 26
    };

    enum { CARD_PICTURE_USED = 1 };         // of cardPictures

    enum Offer {
        OFFER_NOTHING,
        OFFER_TOO_EXPENSIVE,
        OFFER_PICTURE_1,
        OFFER_PICTURE_2,
        OFFER_PICTURE_3,
        OFFER_PICTURE_4
    };

    enum { PICTURE_PRICE = 20, THEME_COUNT = 5 };

    enum CardIntroStep {
        CARD_FIND_TOADSWORTH,
        CARD_WAIT,                          // until its card is in it
        CARD_GROW,
        CARD_SHRINK,
        CARD_WAIT_TO_GATHER,
        CARD_GATHER,
        CARD_WAIT_FOR_MIX,
        CARD_GO_BACK,
        CARD_WAIT_FOR_GAME
    };

    enum PrizeIntroStep {
        PRIZE_FLY,
        PRIZE_GROW,
        PRIZE_SHRINK,
        PRIZE_FIND_TOADSWORTH,
        PRIZE_WAIT
    };

    Toadsworth* toadsworth;                 // NULL until it has found him
    Collider collider;
    ColliderInfo colliderInfo;
    Vec3 colliderScale;
    Vec3 startPosition;
    const StateFunction* updateFunction;
    fx32 gatherX;                           // where the blocks meet
    u8 boughtPicture;                       // from 1, while the player is asked whether to buy it; 0 for none
    u8 offer;                               // Offer: what to ask when the block is back
    u8 lockedPicture;                       // from 1, when it isn't bought yet
    u8 unk4D3;
    bool available;
    u8 rouletteFrame;
    u8 timer;
    u8 kind;                                // Kind
    u8 unk4D8;
    u8 playerSide;                          // bool: who hit it is to the right
    u8 hitDirection;
    u8 number;                              // among the cards or the pictures
    bool used;                              // of a picture: it is the chosen one
    u8 introStep;                           // CardIntroStep, PrizeIntroStep; of a picture: whether it found Toadsworth
    s8 updateStep;                          // -1: the state ends

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~ToadHouseBlock() {}

    // Inline.
    void drawPicture(const GXOamAttr* picture);
    bool findToadsworth();
    bool grow(fx32 step, fx32 maximum);     // true when it is that large
    bool shrink(fx32 step);                 // true when it has its own size again
    void restoreSize();
    bool flyTo(fx32 x);                     // true when it is there
    void open();                            // back in its place after it was hit

    void updateOffer();                     // what the player answered, and the next question
    void dropCard();
    void spawnPrize(u8 card);               // Toadsworth::Card, as the next one
    void spawnCard(u8 card);
    bool updatePlayers();
    bool checkHit();                        // when it was, it moves

    bool updateState();
    bool switchState(const StateFunction& function);
    bool usedState();
    bool hitFromAboveState();
    bool hitFromBelowState();
    bool pictureState();
    bool prizeState();                      // waits to be hit
    bool prizeIntroState();
    bool cardState();                       // waits to be hit
    bool cardIntroState();

    static Object* construct();

    static const StateFunction prizeFunction;
    static const StateFunction pictureFunction;
    static const StateFunction cardFunction;
    static const StateFunction hitFromAboveFunction;
    static const StateFunction prizeIntroFunction;
    static const StateFunction hitFromBelowFunction;
    static const StateFunction usedFunction;
    static const StateFunction cardIntroFunction;

    // Which of Item::prizePictures.
    static const u8 pricePictures[4];               // by lockedPicture, from 1
    static const u8 questionFrames[4];              // of cardPictures instead, by AnimatedTiles::questionBlockFrame
    static const u8 roulettePictures[4];            // by rouletteFrame
    static const u8 pictures[THEME_COUNT];          // by number, as the next one
    static const u8 chosenPictures[THEME_COUNT];
    static const ActorProfile profile;

    static GXOamAttr* const cardPictures[5];
};
CHECK_SIZEOF(ToadHouseBlock, 0x4E0);
