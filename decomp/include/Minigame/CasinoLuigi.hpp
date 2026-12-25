#pragma once

#include "Minigame/Camera.hpp"
#include "Minigame/CasinoToad.hpp"

namespace Minigame {

// ov127: Luigi, who shuffles and deals the cards on the upper screen in the games with cards, and all around him: the casino
// with its lamps and a Toad. A member of the game: create() it, call update() and draw() every frame, setupCamera() once. The
// game starts what he does and sees with the functions below how far he is.
class CasinoLuigi {
public:
    typedef void (CasinoLuigi::*StateFunction)();

    enum AfterDeal {                    // what he does once all cards are dealt
        INVITE,                         // "Here you go": shows the cards
        WAIT_FOR_PLAYER,                // goes on waiting with his hands on the table, also later
        INVITE_2                        // the other gesture
    };

    StateFunction updateFunction;
    Vec3 position;                      // these two are never used
    Vec3s rotation;
    s16 afterDeal;                      // AfterDeal, the game sets it; INVITE at first
    BlendModelAnm model;
    Model casino;
    CasinoToad toad;
    s16* dealtCards;                    // the game's counter, or NULL
    s16 repeats;                        // of the animation: the rounds of a shuffle, how often he cheers
    s16 notifyAt;                       // the rounds left at which the game is told: GameScene::onShuffle()
    s16 shuffleCount;                   // 0..4. The first of five shuffles is a long one
    s16 cardsToDeal;
    s16 lampTimer;
    s16 lampPattern;                    // the lamps that are on, bits
    s16 lightAngle;
    s16 unk2EA;
    ModelFile modelFile;
    ModelFile casinoFile;
    DataFile waitFile;                  // animations
    DataFile shuffleStartFile;
    DataFile shuffleFile;
    DataFile dealStartFile;
    DataFile dealFile;
    DataFile dealEndFile;
    DataFile dealEnd2File;
    DataFile dealWaitFile;
    DataFile winStartFile;
    DataFile winFile;
    DataFile winEndFile;
    DataFile loseFile;
    void* modelData;
    void* casinoData;
    s32 shuffleVoicePlayed;
    s32 dealVoicePlayed;                // since the last shuffle
    s32 visibleNodes;                   // of the model, bits

    CasinoLuigi();
    ~CasinoLuigi();

    bool create();                      // always true
    void update();
    void draw();

    // Starts something. counter: goes up by one with every card that he deals, so that the game can show it.
    void shuffle(s32 unused, s16 cards, s16* counter);      // and then deals. All games have 4 as the first number
    void deal(s16 cards, s16* counter);                     // without shuffling
    void dealMore(s16 cards, s16* counter);                 // the same without taking the cards first
    void win();                         // the player has won
    void lose();                        // the player has lost
    void wait();                        // nothing; each of the others ends with it

    bool isWaiting() const;             // wait()
    bool isDealing() const;             // deal() or dealMore(), also as shuffle() goes over to it
    bool isWaitingAfterDeal() const;    // like isWaiting(), but false with WAIT_FOR_PLAYER

    static void setupCamera(Camera* camera);        // in front of the table

    void resetMatrices();
    void hideNode(NNSG3dRS* rs);        // if it isn't in visibleNodes
    static void onNode(NNSG3dRS* rs);

    void playAnimation(const DataFile& file, FrameCtrl::Type type) { model.pushAnimation(file.data, 0, 0, type, FX32(0.5), 0); }
    bool isPlaying(const DataFile& file) const { return model.currentAnimation == NNS_G3dGetAnmByIdx(file.data, 0); }

    // States.
    void updateWait();
    void updateShuffle();
    void updateDeal();
    void updateDealMore();
    void updateWin();
    void updateLose();

    bool isInState(StateFunction function) const { return updateFunction == function; }
};
CHECK_SIZEOF(CasinoLuigi, 0x370);

inline bool isSet(const CasinoLuigi::StateFunction& function) { return *(const u32*)&function != 0; }

}
