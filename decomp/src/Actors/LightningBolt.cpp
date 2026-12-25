// ov017
#include "Actors/LightningBolt.hpp"
#include "Actors/Lakithunder.hpp"
#include "Game/Stage.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_LIGHTNING_BOLT = 0x61 };

enum {                                      // in the boss's file
    PARTICLE_BOLT = 0x11,                   // three each
    PARTICLE_GROUND = 0x14
};

enum { SHAKE_THUNDER = 6 };

#define FRONT FX32(512)                     // z
#define GROUND_Y FX32(-224)
#define GROW_STEP FX32(8)

const AcConfig LightningBolt::acConfig = {
    { 0, FX32(-96), FX32(4), FX32(96) }, GROUP_ITEM, ATTACK_NONE, AC_PLAYERS, 0, 0, LightningBolt::activeCallback
};
const s32 LightningBolt::burnSFX[2] = { SFX_BURN_MARIO, SFX_BURN_LUIGI };
const ActorProfile LightningBolt::profile = { LightningBolt::construct, OBJECT_LIGHTNING_BOLT, 0xFD, NULL };

inline void LightningBolt::applyHitbox()
{
    activeCollider.config.rect.x = hitbox.x;
    activeCollider.config.rect.y = hitbox.y;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
}

void LightningBolt::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    LightningBolt* bolt = (LightningBolt*)self.owner;
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    Player* player = (Player*)other.owner;
    s8 playerID = player->linkedPlayerID;
    if (!player->dealDamage(*bolt, 0, FX32(4), DAMAGE_HIT) || bolt->playerHit[playerID])
        return;
    bolt->playerHit[playerID] = true;
    Vec3& place = bolt->hitPositions[playerID];
    place.x = player->position.x;
    place.y = player->position.y;
    place.z = FRONT;
    bolt->lakithunder->boltHitPlayer = true;
    SND::playSFX(burnSFX[playerID], &place);
}

void LightningBolt::setLakithunder(Lakithunder* owner)
{
    lakithunder = owner;
}

LightningBolt* LightningBolt::spawn(const Vec3& position)
{
    return (LightningBolt*)spawnActor(OBJECT_LIGHTNING_BOLT, 0, &position, NULL, NULL, NULL);
}

s32 LightningBolt::onDestroy()
{
    return 1;
}

void LightningBolt::onCleanupResources()
{
}

s32 LightningBolt::onRender()
{
    return 1;
}

bool LightningBolt::updateMain()
{
    if (Stage::globalCollisionTrigger & COLLISION_STAGE_BEATEN)
        Base::destroy();
    else
        updateState(0);
    return true;
}

s32 LightningBolt::onCreate()
{
    playerHit[1] = false;
    playerHit[0] = playerHit[1];
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = FRONT;
    for (s32 i = 0; i < EMITTER_COUNT; i++) {
        boltEmitterIDs[i] = 0;
        groundEmitterIDs[i] = 0;
    }
    endTimer = 0;
    groundTimer = 0;
    shakes = false;
    shakeTimer = 0;
    switchState(&LightningBolt::strikeState, 0);
    collisionType = 0;
    return 1;
}

bool LightningBolt::strikeState(s32 arg)
{
    if (updateStep == 0) {
        forceRender = true;
        activeCollider.init(this, acConfig, LAYER_FRONT);
        hitbox.x = 0;
        hitbox.y = FX32(-8);
        hitbox.halfWidth = FX32(4);
        hitbox.halfHeight = FX32(8);
        halfHeight = FX32(8);
        depth = FX32(8);
        applyHitbox();
        activeCollider.link();
        timer = 16;
        ending = false;
        groundTimer = 7;
        shakeTimer = 9;
        growTimer = 3;
        shrinking = false;
        SND::playSFX(SFX_THUNDER, &position);
        updateStep++;
        return true;
    }
    if (updateStep == -1) {
        forceRender = false;
        return true;
    }

    u8 shook = shakes;
    shakes = false;
    position.x = lakithunder->position.x;
    if (!ending) {
        timer--;
        if (timer == 0) {
            lakithunder->boltHitPlayer = false;
            for (s32 i = 0; i < EMITTER_COUNT; i++)
                Particle::Handler::stopEmitterGenerationBoss(boltEmitterIDs[i]);
            ending = true;
            endTimer = 11;
        }
    } else {
        if (endTimer != 0)
            endTimer--;
        if (endTimer == 4)
            activeCollider.unlink();
        if (endTimer == 0) {
            Base::destroy();
            return true;
        }
    }
    if (shakeTimer != 0)
        shakeTimer--;
    if (shakeTimer == 0)
        shakes = true;
    if (groundTimer != 0)
        groundTimer--;
    if (groundTimer == 0 && !ending) {
        Vec3 place = position;
        fx32 floor = GROUND_Y;
        place.y = GROUND_Y;
        for (s32 i = 0; i < EMITTER_COUNT; i++)
            groundEmitterIDs[i] = Particle::Handler::runEmitterBoss(groundEmitterIDs[i], PARTICLE_GROUND + i, place,
                                                                    NULL, &floor, NULL, NULL);
    }
    for (s32 i = 0; i < EMITTER_COUNT; i++)
        boltEmitterIDs[i] = Particle::Handler::runEmitterBoss(boltEmitterIDs[i], PARTICLE_BOLT + i, position, NULL,
                                                              NULL, NULL, NULL);
    if (shook != shakes && shakes)
        ViewShaker::start(SHAKE_THUNDER, viewID);

    if (growTimer != 0)
        growTimer--;
    if (!shrinking) {
        if (growTimer == 0) {
            halfHeight += GROW_STEP;
            if (halfHeight >= FX32(48))
                halfHeight = FX32(64);
        }
        depth = halfHeight;
        if (ending)
            shrinking = true;
    } else {                                // from above
        halfHeight -= GROW_STEP;
        if (halfHeight <= FX32(8))
            halfHeight = FX32(8);
        depth += GROW_STEP;
        if (depth >= FX32(112))
            depth = FX32(112);
    }
    hitbox.y = -depth;
    hitbox.halfHeight = halfHeight;
    applyHitbox();
    return true;
}

bool LightningBolt::updateState(s32 arg)
{
    return (this->*updateFunction)(arg);
}

bool LightningBolt::switchState(StateFunction function, s32 arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

Object* LightningBolt::construct()
{
    return new LightningBolt;
}
