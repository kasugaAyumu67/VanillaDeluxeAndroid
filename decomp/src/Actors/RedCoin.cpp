// ov054
#include "Actors/RedCoin.hpp"
#include "Actors/Item.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_ITEM = 0x1F };
enum { SFX_RED_COIN = 0x129, SFX_STOCK_ITEM = 0x17E };
enum { PARTICLE_COIN = 0xEA };
enum { SPRITE_COIN = 15 };                  // the first one in Stage::anmTilesOamTable
enum { COIN_PALETTE = 1, COIN_LAYER = 3 };

enum { NUMBER_STAY_TIME = 8, PALETTE_TIME = 5, NUMBER_BEATS_COUNT = 4 };
#define PARTICLE_Z FX32(512)
#define NUMBER_MAX_SCALE 0x1664
#define NUMBER_SCALE_STEP 0x8F

const RedCoin::StateFunction RedCoin::hiddenFunction = &RedCoin::hiddenState;
const RedCoin::StateFunction RedCoin::collectedFunction = &RedCoin::collectedState;
const RedCoin::StateFunction RedCoin::shownFunction = &RedCoin::shownState;

const u16 RedCoin::palettes[4] = { 0, 1, 14, 1 };
const u32 RedCoin::rewardSettings[3] = {
    ITEM_IN_FRONT | Item::SETTING_DROP | ITEM_MULTI_COIN_MUSHROOM,
    ITEM_IN_FRONT | Item::SETTING_DROP | ITEM_FLOWER,
    ITEM_IN_FRONT | Item::SETTING_DROP | ITEM_ONE_UP
};
enum Reward { REWARD_MUSHROOM, REWARD_FLOWER, REWARD_ONE_UP };

const ActorProfile RedCoin::profile = { RedCoin::construct, 0x50, 0x5F, NULL };
const ColliderInfo RedCoin::colliderInfo = { FX32(-8), FX32(16), FX32(8), 0, NULL, NULL, NULL };

s32 RedCoin::onRender()
{
    if (number != 0) {
        OAM::drawSprite(Effect::redNumberPictures[number - 1], position.x, position.y + FX32(8), OAM::FLAGS_NONE,
                        palette, COIN_LAYER, &numberScale, 0, NULL, OAM::SETTINGS_NONE);
    } else if (shown) {
        u8 frame = AnimatedTiles::coinFrame;
        OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_COIN + frame], position.x, position.y + FX32(8),
                        (OAM::Flags)getSpriteFlags(0), COIN_PALETTE, COIN_LAYER, NULL, 0, NULL, OAM::SETTINGS_NONE);
    }
    return 1;
}

bool RedCoin::updateMain()
{
    collider.unlink();
    updateState();
    destroyInactive(0);
    if (shown)
        collider.updatePosition();
    return true;
}

s32 RedCoin::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 RedCoin::onCreate()
{
    allSettings = settings;
    ringID = allSettings & SETTING_RING;
    number = 0;
    collider.init(this, colliderInfo, TILE_COIN_ACTOR, 0, NULL);
    collider.link();
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    alpha = 0xFF;
    fogFlag = false;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 16;
    renderSize.y = 16;
    if (Stage::spawningEvents & Stage::events) {
        shown = true;
        switchState(shownFunction);
    } else {
        shown = false;
        switchState(hiddenFunction);
    }
    return 1;
}

bool RedCoin::collectedState()
{
    if (updateStep == 0) {
        updateStep++;
        numberStep = NUMBER_FLIES;
        numberTimer = 0;
        shrinks = false;
        beats = 0;
        targetVelocity.y = FX32(-4);
        accelV = FX32(-0.1875);
        velocity.y = FX32(3);
        numberScale.x = FX32(1);
        numberScale.y = FX32(1);
        paletteTimer = PALETTE_TIME;
        paletteFrame = 0;
        palette = 0;
        activeSize.x = 16;
        activeSize.y = 16;
        viewOffset.x = 0;
        viewOffset.y = 16;
        renderSize.x = 32;
        renderSize.y = 32;
    } else if (updateStep != -1) {
        if (numberStep == NUMBER_FLIES) {
            updateVerticalVelocity();
            applyMovement();
            if (velocity.y <= FX32(-1.5)) {
                numberTimer = NUMBER_STAY_TIME;
                numberStep = NUMBER_STAYS;
            }
        } else if (numberStep == NUMBER_STAYS) {
            countDown(numberTimer);
            if (numberTimer == 0) {
                if (number == COIN_COUNT)
                    numberStep = NUMBER_BEATS;
                else
                    Base::destroy();
            }
        }

        if (number == COIN_COUNT) {
            if (!shrinks) {
                numberScale.x += NUMBER_SCALE_STEP;
                if (numberScale.x >= NUMBER_MAX_SCALE) {
                    numberScale.x = NUMBER_MAX_SCALE;
                    shrinks = true;
                    if (beats == 1)
                        dropReward();
                }
            } else {
                numberScale.x -= NUMBER_SCALE_STEP;
                if (numberScale.x <= FX32(1)) {
                    numberScale.x = FX32(1);
                    shrinks = false;
                    beats++;
                    if (beats >= NUMBER_BEATS_COUNT)
                        Base::destroy();
                }
            }
            numberScale.y = numberScale.x;
            countDown(paletteTimer);
            if (paletteTimer == 0) {
                paletteTimer = PALETTE_TIME;
                paletteFrame++;
                if (paletteFrame >= 4)
                    paletteFrame = 0;
                palette = palettes[paletteFrame];
            }
        }
    }
    return true;
}

bool RedCoin::shownState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (!updateCollected() && !(eventMask & Stage::events)) {
            Stage::redCoinCounts[ringID] = 0;
            shown = false;
            switchState(hiddenFunction);
        }
    }
    return true;
}

bool RedCoin::hiddenState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (eventMask & Stage::events) {
            shown = true;
            switchState(shownFunction);
        }
    }
    return true;
}

void RedCoin::dropReward()
{
    Vec3 place(0, 0, 0);
    Player* player = Game::getPlayer(0);
    Vec3 playerPosition = player->position;
    place.x = playerPosition.x & Game::wrapX;
    place.y = FX32(-2) - Stage::cameraY[0];
    u32 reward;
    if (player->currentPowerup == POWERUP_SMALL || player->currentPowerup == POWERUP_MINI)
        reward = REWARD_MUSHROOM;
    else if (player->currentPowerup == POWERUP_SUPER)
        reward = REWARD_FLOWER;
    else
        reward = REWARD_ONE_UP;
    if (reward == REWARD_ONE_UP)
        SND::playSFX(SFX_STOCK_ITEM, &position);
    Actor::spawnActor(OBJECT_ITEM, rewardSettings[reward], &place, NULL, NULL, NULL);
}

bool RedCoin::updateCollected()
{
    if (collider.collisionResult & CollisionMgr::COLLECTED) {
        Game::addPlayerCoin(Game::getLocalPlayer()->linkedPlayerID);
        Stage::redCoinCounts[ringID]++;
        Vec3 center(position.x, position.y + FX32(8), PARTICLE_Z);
        Particle::Handler::createParticle(PARTICLE_COIN, center);
        number = Stage::redCoinCounts[ringID];
        if (number >= COIN_COUNT)
            number = COIN_COUNT;
        SND::playSFX(SFX_RED_COIN, &position, (u8)number);
        if (Stage::redCoinCounts[ringID] >= COIN_COUNT)
            Stage::redCoinCounts[ringID] = 0;
        switchState(collectedFunction);
        return true;
    }
    collider.link();
    return false;
}

bool RedCoin::updateState()
{
    if (updateFunction == NULL)
        switchState(shownFunction);
    return (this->**updateFunction)();
}

bool RedCoin::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

Object* RedCoin::construct()
{
    return new RedCoin;
}
