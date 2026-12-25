// ov010
#include "Actors/Item.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageHUD.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { SFX_CARD_HIDDEN = 0x18B, SFX_BOWSER_CARD = 0x18E };

enum { OBJECT_CARD_ITEM = 0x20, OBJECT_TOADSWORTH = 0x86 };

static inline Toadsworth* findToadsworth()
{
    return (Toadsworth*)ProcessManager::getNextObjectByObjectID(OBJECT_TOADSWORTH, NULL);
}

bool Item::prizeCardState()
{
    enum { FIND_TOADSWORTH, RISE, SHOW, FALL };

    if (updateStep == 0) {
        updateStep++;
        velocity.y = FX32(5);
        cardStep = FIND_TOADSWORTH;
    } else if (cardStep == FIND_TOADSWORTH) {
        Toadsworth* found = findToadsworth();
        if (found != NULL) {
            toadsworth = found;
            cardStep = RISE;
        }
    } else if (cardStep == RISE) {
        applyMovement();
        if (position.y >= targetY - FX32(16)) {
            scale.x += FX32(0.375);
            if (scale.x >= FX32(1))
                scale.x = FX32(1);
            scale.y = scale.x;
        }
        if (position.y >= targetY)
            position.y = targetY;
        if (position.y == targetY && scale.x == FX32(1)) {
            cardStep = SHOW;
            timer = 120;
            scale.x = FX32(1);
            scale.y = FX32(1);
            velocity.x = 0;
            velocity.y = 0;
            cardLayer = 0;
            spriteFlags = OAM::PRIORITY_0;
        }
    } else if (cardStep == SHOW) {
        countDown(timer);
        if (timer == 0) {
            cardStep = FALL;
            accelV = FX32(-0.625);
            targetVelocity.y = FX32(-10);
            velocity.y = FX32(7);
            velocity.x = FX32(1.625);
            unk56C = 0;
            activeSize.x = 416;
            activeSize.y = 16;
            viewOffset.x = 0;
            viewOffset.y = 16;
            renderSize.x = 32;
            renderSize.y = 64;
        }
    } else if (cardStep == FALL) {
        updateVerticalVelocity();
        applyMovement();
        cardAngle += 0x1000;
        FxRect box = { 0, 0, FX32(20), FX32(20) };
        if (Stage::isOutsideCamera(position, box, Game::localPlayerID)) {
            toadsworth->unk500 |= 1;
            u32 winner = Game::localPlayerID;
            Game::getPlayer(winner);
            if (prizeID == TYPE_CARD_MEGA_MUSHROOM - TYPE_CARD_MUSHROOM) {
                if (Game::getPlayerInventoryPowerup(winner) == STORED_MEGA_MUSHROOM) {
                    getCollectablePoints(4, winner);
                    SND::playSFX(SFX_ITEM_STORED);
                } else {
                    StageHUD::giveItem(winner, STORED_MEGA_MUSHROOM);
                }
            } else {
                storePowerup(winner, prizePowerups[prizeID], Game::getPlayerInventoryPowerup(winner));
            }
            Base::destroy();
        }
    }
    return true;
}

bool Item::cardHideState()
{
    enum { FIND_TOADSWORTH, FLY, WAIT, SINK };

    if (updateStep == 0) {
        updateStep++;
        cardStep = FIND_TOADSWORTH;
        spriteFlags = OAM::PRIORITY_0;
    } else if (cardStep == FIND_TOADSWORTH) {
        Toadsworth* found = findToadsworth();
        if (found != NULL) {
            toadsworth = found;
            cardStep = FLY;
            targetX = toadsworth->cardX[cardID];
            targetY = toadsworth->cardY[cardID] + FX32(32);
        }
    } else if (cardStep == FLY) {
        Vec3 way(targetX - position.x, targetY - position.y, 0);
        way = normalizeSafe(way);
        way *= FX32(4);
        velocity.x = way.x;
        velocity.y = way.y;
        velocity.z = 0;
        applyMovement();
        if (MATH_ABS(targetX - position.x) <= FX32(4) && MATH_ABS(targetY - position.y) <= FX32(4)) {
            position.x = targetX;
            position.y = targetY;
            cardStep = WAIT;
        }
    } else if (cardStep == WAIT) {
        if (cardID == (u8)(toadsworth->nextHiddenCard - 1)) {
            cardStep = SINK;
            targetY = toadsworth->cardY[cardID];
            velocity.x = 0;
            velocity.y = FX32(-3);
            spriteFlags = OAM::PRIORITY_2;
        }
    } else if (cardStep == SINK) {
        scale.x -= FX32(0.125);
        if (scale.x <= FX32(0.25))
            scale.x = FX32(0.25);
        scale.y = scale.x;
        applyMovement();
        if (position.y <= targetY) {
            toadsworth->cardsHidden |= 1 << cardID;
            SND::playSFX(SFX_CARD_HIDDEN, &position);
            Base::destroy();
        }
    }
    return true;
}

// Until the last one, bit 4 of direction is the way that the next one goes, as in the settings of a card.
bool Item::cardThreeUpState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 8;
    } else if (cooldownA == 0) {
        cooldownA = 8;
        spawnedOneUps++;
        direction ^= 0x10;
        if (spawnedOneUps >= 2) {
            direction = direction >> 4 & 1;
            becomeOneUp();
            velocity.y = FX32(3);
        } else {
            spawnCardOneUp();
        }
    }
    return true;
}

bool Item::cardState()
{
    enum { WAIT, PULSATE };

    if (updateStep == 0) {
        updateStep++;
        cooldownA = type == TYPE_CARD_DOUBLE ? 80 : 16;
        cardStep = WAIT;
    } else if (cardStep == WAIT) {
        if (type == TYPE_CARD_DOUBLE) {
            if (toadsworth->cardsResolved)
                Base::destroy();
        } else if (type == TYPE_CARD_BOWSER) {
            if (cooldownA == 0) {
                cardStep = PULSATE;
                timer = 120;
                cardShrinks = false;
                SND::playSFX(SFX_BOWSER_CARD, &position);
            }
        } else {
            if (!isDoubled && toadsworth->doubled) {
                isDoubled = true;
                toadsworth->cardsShown &= (u8)~(1 << cardID);
                spawnDoubledCard();
            }
            if (toadsworth->cardsResolved) {
                if (type == TYPE_CARD_ONE_UP) {
                    direction = Net::getRandomBelow(2);
                    becomeOneUp();
                }
                if (type == TYPE_CARD_THREE_UP) {
                    spawnedOneUps = 0;
                    direction = Net::getRandomBelow(2) << 4;
                    spawnCardOneUp();
                    switchState(&Item::cardThreeUpState);
                }
            }
        }
    } else if (cardStep == PULSATE) {
        if (timer >= 60) {
            if (!cardShrinks) {
                scale.x += FX32(0.125);
                if (scale.x >= FX32(1.25)) {
                    scale.x = FX32(1.25);
                    cardShrinks = true;
                }
            } else {
                scale.x -= FX32(0.0625);
                if (scale.x <= FX32(1)) {
                    scale.x = FX32(1);
                    cardShrinks = false;
                }
            }
        } else {
            scale.x = FX32(1);
        }
        countDown(timer);
        if (timer == 0) {
            toadsworth->cardsResolved = true;
            Base::destroy();
        }
        scale.y = scale.x;
    }
    return true;
}

bool Item::cardRiseState()
{
    enum { FIND_TOADSWORTH, RISE };

    if (updateStep == 0) {
        updateStep++;
        targetVelocity.y = FX32(0.25);
        accelV = FX32(-0.0625);
        velocity.y = FX32(2);
        cardStep = FIND_TOADSWORTH;
    } else if (cardStep == FIND_TOADSWORTH) {
        Toadsworth* found = findToadsworth();
        if (found != NULL) {
            toadsworth = found;
            cardStep = RISE;
            if (type == TYPE_CARD_DOUBLE)
                toadsworth->doubled = true;
            else
                isDoubled = toadsworth->doubled;
        }
    } else {
        updateVerticalVelocity();
        applyMovement();
        if (position.y >= targetY) {
            position.y = targetY;
            switchState(&Item::cardState);
            toadsworth->cardsShown |= 1 << cardID;
        }
    }
    return true;
}

void Item::becomeOneUp()
{
    Vec3 middle = position;
    middle.y += FX32(8);
    spawnSmoke(middle);
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    collisionMgr.lastPosition.x = position.x;
    type = TYPE_ONE_UP;
    spawnItem = ITEM_ONE_UP;
    scale.x = FX32(1);
    scale.y = FX32(1);
    spawnBehavior = SPAWN_BIG_BOUNCE;
    wobbleStep = 0;
    startMoving();
    activeCollider.link();
    velocity.y = FX32(3.625);
    velocity.x = cardVelocitiesX[(u8)Net::getRandomBelow(3)][direction];
}

void Item::spawnCardOneUp()
{
    Vec3 place = position;
    Actor::spawnActor(OBJECT_CARD_ITEM, direction, &place, NULL, NULL, NULL);
}

void Item::spawnDoubledCard()
{
    Vec3 place = position;
    place.y -= FX32(16);
    Actor::spawnActor(OBJECT_CARD_ITEM, spawnItem | 0x10 | cardID << 8, &place, NULL, NULL, NULL);
}
