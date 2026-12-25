#pragma once

#include "Math/Vec.hpp"

namespace Minigame {

// ov127: a character that falls onto the trampolines that the players draw, in Trampoline Time and its versus game. The
// trampoline fills in the contact.
class TrampolineJumper {
public:
    enum Contact {
        NO_CONTACT,
        BOUNCE,
        SUPER_BOUNCE,                   // off a short trampoline or near the middle of one
        TURN_AROUND
    };

    Vec3 trampolineNormal;              // upwards
    fx32 trampolineOffset;              // from its middle to where the character hit it
    fx32 trampolineHalfWidth;
    u16 contact;                        // Contact

    TrampolineJumper();

    virtual const Vec3* getPosition() = 0;
    virtual const Vec3* getLastPosition() = 0;
    virtual const Vec3* getVelocity() = 0;
    virtual bool canBounce() = 0;       // false while it isn't in play
    virtual void clearContact();
};
CHECK_SIZEOF(TrampolineJumper, 0x20);

}
