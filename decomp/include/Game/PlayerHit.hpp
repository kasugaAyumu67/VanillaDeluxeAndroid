#pragma once

#include "Player/Player.hpp"

// For fireballs and projectiles: they aren't actors, so the player is hurt by nobody.
inline void hurtByNobody(Player& player)
{
    StageActor* nobody = NULL;
    player.dealDamage(*nobody, 0, FX32(4), DAMAGE_HIT);
}
