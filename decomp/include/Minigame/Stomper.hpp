#pragma once

#include "Math/Vec.hpp"

namespace Minigame {

// ov127: a character that Fly Guys can meet (FlyGuys::addStomper). They look at where it is and how fast it moves, and leave
// their answer in contact, which its state functions handle and clear in the next frame.
class Stomper {
public:
    enum Contact {
        NO_CONTACT,
        STOMPED,                        // it jumped on one: bounces off
        HURT                            // it hit one from the side or from below
    };

    Vec3 contactPosition;               // where the Fly Guy was
    u16 contact;                        // Contact

    Stomper();

    virtual const Vec3* getPosition() = 0;
    virtual const Vec3* getVelocity() = 0;
    virtual bool canStomp() = 0;        // false while it isn't in play
    virtual s32 getPlayer();            // whose it is, for the points: 0
};
CHECK_SIZEOF(Stomper, 0x18);

}
