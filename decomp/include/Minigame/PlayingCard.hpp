#pragma once

#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

namespace Minigame {

#define CARD_SUIT_COUNT 4
#define CARD_NUMBER_COUNT 13

// ov129: a playing card with numbers (FILE_PLAYING_CARD...). Each player can see something else of it. The games' cards are
// derived classes.
class PlayingCard {
public:
    enum Suit { CLUBS, SPADES, HEARTS, DIAMONDS };

    Vec2 position;                      // the middle, in pixels; on the lower screen
    Vec2 target;
    Vec2 step;                          // to target, per frame
    u8 suit;                            // Suit
    u8 number;                          // 1 to 13: ace to king
    bool faceUp[4];                     // for each player
    fx32 turned[4];                     // how far: 0 to 4, face up
    s32 moveFrames;
    s32 owner;                          // whose it is, -1: nobody's
    bool visible[4];                    // for each player
    fx32 turnSpeed;
    s32 priority;

    PlayingCard() {}
    ~PlayingCard() {}
    virtual Vec2 getPosition();         // where to draw it
    virtual void onSetup();             // these four are empty
    virtual void onUpdate();
    virtual void onDraw();              // before the card,
    virtual void onDrawn();             // after it

    void setup(const Vec2& position, s32 suit, s32 number, bool faceUp);
    void update();
    void draw();
    void moveTo(const Vec2& target, s32 frames);
    bool isTouched();                   // by its owner; not while it moves
    void show();
    void hide();
    void turnUp();
    void turnUpForOwner();
    void turnDown();

    static const GXOamAttr* const pictures[3 + CARD_SUIT_COUNT * CARD_NUMBER_COUNT * 2];     // turning from the back, then for
                                                                        // each card the whole face and the turning one
};
CHECK_SIZEOF(PlayingCard, 0x54);

}
