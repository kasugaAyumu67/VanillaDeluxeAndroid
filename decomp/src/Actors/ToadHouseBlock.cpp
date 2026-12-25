// ov123
#include "Actors/ToadHouseBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Game.hpp"
#include "Game/StageHUD.hpp"
#include "Game/StageScene.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Save.hpp"

enum { OBJECT_CARD_ITEM = 0x20, OBJECT_TOADSWORTH = 0x86 };

enum {
    SFX_ITEM_OUT = 0x174,
    SFX_ROULETTE = 0x18A,
    SFX_BLOCK_FLIES = 0x18C
};

enum { ROULETTE_TIME = 9 };                 // for each item

#define HIT_SPEED FX32(2)
#define HIT_GRAVITY FX32(0.28125)
#define HIT_MAX_SCALE FX32(1.28125)
#define HIT_SCALE_STEP FX32(0.0546875)
#define INTRO_MAX_SCALE FX32(1.25)
#define GATHER_SPEED FX32(4)

const u8 ToadHouseBlock::pricePictures[4] = { 28, 28, 28, 28 };
const u8 ToadHouseBlock::questionFrames[4] = { 0, 2, 3, 4 };
const u8 ToadHouseBlock::roulettePictures[4] = { 5, 6, 7, 8 };
const u8 ToadHouseBlock::pictures[THEME_COUNT] = { 21, 22, 23, 24, 25 };
const u8 ToadHouseBlock::chosenPictures[THEME_COUNT] = { 16, 17, 18, 19, 20 };

const ToadHouseBlock::StateFunction ToadHouseBlock::prizeFunction = &ToadHouseBlock::prizeState;
const ToadHouseBlock::StateFunction ToadHouseBlock::pictureFunction = &ToadHouseBlock::pictureState;
const ToadHouseBlock::StateFunction ToadHouseBlock::cardFunction = &ToadHouseBlock::cardState;
const ToadHouseBlock::StateFunction ToadHouseBlock::hitFromAboveFunction = &ToadHouseBlock::hitFromAboveState;
const ToadHouseBlock::StateFunction ToadHouseBlock::prizeIntroFunction = &ToadHouseBlock::prizeIntroState;
const ToadHouseBlock::StateFunction ToadHouseBlock::hitFromBelowFunction = &ToadHouseBlock::hitFromBelowState;
const ToadHouseBlock::StateFunction ToadHouseBlock::usedFunction = &ToadHouseBlock::usedState;
const ToadHouseBlock::StateFunction ToadHouseBlock::cardIntroFunction = &ToadHouseBlock::cardIntroState;

const ActorProfile ToadHouseBlock::profile = { ToadHouseBlock::construct, 0x108, 0xB9, NULL };

inline void ToadHouseBlock::drawPicture(const GXOamAttr* picture)
{
    OAM::drawSprite(picture, position.x, position.y + spriteScale.y * 8, OAM::PRIORITY_2, 0, 0, &spriteScale, 0, NULL,
                    OAM::SETTINGS_NONE);
}

inline bool ToadHouseBlock::findToadsworth()
{
    Toadsworth* found = (Toadsworth*)ProcessManager::getNextObjectByObjectID(OBJECT_TOADSWORTH, NULL);
    if (found == NULL)
        return false;
    toadsworth = found;
    return true;
}

inline bool ToadHouseBlock::grow(fx32 step, fx32 maximum)
{
    bool done = false;
    spriteScale.x += step;
    if (spriteScale.x >= maximum) {
        spriteScale.x = maximum;
        done = true;
    }
    spriteScale.y = spriteScale.x;
    return done;
}

inline bool ToadHouseBlock::shrink(fx32 step)
{
    bool done = false;
    spriteScale.x -= step;
    if (spriteScale.x <= FX32(1)) {
        spriteScale.x = FX32(1);
        done = true;
    }
    spriteScale.y = spriteScale.x;
    return done;
}

inline void ToadHouseBlock::restoreSize()
{
    spriteScale.x = FX32(1);
    spriteScale.y = FX32(1);
}

inline bool ToadHouseBlock::flyTo(fx32 x)
{
    Vec3 way(x - position.x, 0, 0);
    way = normalizeSafe(way);
    way *= GATHER_SPEED;
    velocity.x = way.x;
    velocity.y = 0;
    velocity.z = 0;
    applyMovement();
    if (MATH_ABS(x - position.x) > GATHER_SPEED)
        return false;
    position.x = x;
    return true;
}

inline void ToadHouseBlock::open()
{
    if (kind == KIND_CARD) {
        switchState(usedFunction);
        dropCard();
    } else if (kind == KIND_ROULETTE) {
        switchState(usedFunction);
        spawnPrize(rouletteFrame + Toadsworth::PRIZE_MUSHROOM);
    } else if (kind == KIND_ITEM) {
        switchState(usedFunction);
        spawnPrize(Toadsworth::PRIZE_MEGA_MUSHROOM);
    } else {
        switchState(pictureFunction);
    }
}

s32 ToadHouseBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

void ToadHouseBlock::onCleanupResources()
{
}

s32 ToadHouseBlock::onRender()
{
    if (kind == KIND_CARD) {
        drawPicture(cardPictures[used ? CARD_PICTURE_USED : questionFrames[AnimatedTiles::questionBlockFrame]]);
    } else if (kind == KIND_ROULETTE) {
        if (!used)
            drawPicture(Item::prizePictures[roulettePictures[rouletteFrame]]);
        drawPicture(Item::prizePictures[used ? PICTURE_ROULETTE_USED : PICTURE_ROULETTE]);
    } else if (kind == KIND_PICTURE) {
        s32 picture = PICTURE_NOT_AVAILABLE;
        if (available)
            picture = used ? chosenPictures[number] : pictures[number];
        drawPicture(Item::prizePictures[picture]);
        if (lockedPicture != 0) {
            OAM::drawSprite(Item::prizePictures[pricePictures[lockedPicture - 1]], position.x, startPosition.y + FX32(40),
                            OAM::PRIORITY_2, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
        }
    } else {
        drawPicture(Item::prizePictures[used ? PICTURE_ITEM_USED : PICTURE_ITEM + AnimatedTiles::questionBlockFrame]);
    }
    return 1;
}

s32 ToadHouseBlock::onUpdate()
{
    updateState();
    collider.updatePosition();
    hit = HIT_NONE;
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    simplePlayerCollisionResult = 0;
    return 1;
}

static inline s32 getChosenTheme()
{
    s32 theme = Save::mainSave.bottomScreenTheme;
    return theme >= ToadHouseBlock::THEME_COUNT ? 0 : theme;
}

s32 ToadHouseBlock::onCreate()
{
    u32 bits = settings;
    number = bits & SETTING_NUMBER;
    kind = bits >> SETTING_KIND_SHIFT & 0xF;
    if (bits & SETTING_PICTURE)
        kind = KIND_PICTURE;
    scoreCombo = 1;
    position.x += FX32(8);
    position.y -= FX32(16);
    restY = position.y;
    if (bits & SETTING_HALF_TILE)
        position.x += FX32(8);
    startPosition.x = position.x;
    startPosition.y = position.y;
    startPosition.z = position.z;
    reset();

    if (kind == KIND_CARD) {
        switchState(cardIntroFunction);
        used = true;
    } else if (kind == KIND_PICTURE) {
        used = false;
        lockedPicture = 0;
        available = true;
        if (number == getChosenTheme())
            used = true;
        if (number == 1) {
            if (!(Save::mainSave.completion & MainSave::UNLOCKED_BG1))
                lockedPicture = 1;
        } else if (number == 2) {
            if (!(Save::mainSave.completion & MainSave::UNLOCKED_BG2))
                lockedPicture = 2;
        } else if (number == 3) {
            if (!(Save::mainSave.completion & MainSave::UNLOCKED_BG3))
                lockedPicture = 3;
        } else if (number == 4) {
            if (!(Save::mainSave.completion & MainSave::ALL_STAR_SIGNS_REMOVED))
                available = false;
            else if (!(Save::mainSave.completion & MainSave::UNLOCKED_BG4))
                lockedPicture = 4;
        }
        switchState(pictureFunction);
    } else {
        restY = restY + FX32(32) & -FX32(16);
        switchState(prizeIntroFunction);
        used = false;
    }

    introStep = 0;
    unk4D8 = 0;
    hitDirection = Block::RIGHTWARDS;
    playerSide = 0;
    rouletteFrame = 0;
    unk4D3 = 0;
    toadsworth = NULL;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale.x = scale.x;
    colliderScale.y = scale.y;
    colliderScale.z = scale.z;
    colliderInfo.topCallback = topKnockCallback;
    colliderInfo.bottomCallback = bottomKnockCallback;
    colliderInfo.sideCallback = NULL;
    if (kind == KIND_CARD) {
        colliderInfo.left = FX32(-8);
        colliderInfo.top = FX32(16);
        colliderInfo.right = FX32(8);
        colliderInfo.bottom = 0;
    } else if (kind == KIND_PICTURE) {
        colliderInfo.left = FX32(-16);
        colliderInfo.top = FX32(25);
        colliderInfo.right = FX32(16);
        colliderInfo.bottom = FX32(-10);
    } else {
        colliderInfo.left = FX32(-20);
        colliderInfo.top = FX32(26);
        colliderInfo.right = FX32(20);
        colliderInfo.bottom = FX32(-10);
    }
    collider.init(this, colliderInfo, 0, LAYER_FRONT, &colliderScale);
    collider.tileType = TILE_QUESTION_BLOCK_2F;
    return 1;
}

bool ToadHouseBlock::usedState()
{
    if (updateStep == 0) {
        updateStep++;
        used = true;
        colliderInfo.topCallback = NULL;
        colliderInfo.bottomCallback = NULL;
        collider.init(this, colliderInfo, 0, LAYER_FRONT, &colliderScale);
    }
    return true;
}

bool ToadHouseBlock::hitFromAboveState()
{
    if (updateStep == 0) {
        velocity.y = -HIT_SPEED;
        updateStep++;
    } else if (updateStep != -1) {
        velocity.y += HIT_GRAVITY;
        if (velocity.y >= HIT_SPEED)
            velocity.y = HIT_SPEED;
        if (velocity.y < 0) {
            grow(HIT_SCALE_STEP, HIT_MAX_SCALE);
        } else {
            updateOffer();
            shrink(HIT_SCALE_STEP);
        }
        applyVelocity();
        if (position.y >= restY) {
            position.y = restY;
            restoreSize();
            hitDirection = Block::UPWARDS;
            open();
        }
    }
    return true;
}

bool ToadHouseBlock::hitFromBelowState()
{
    if (updateStep == 0) {
        velocity.y = HIT_SPEED;
        updateStep++;
        boughtPicture = 0;
    } else if (updateStep != -1) {
        velocity.y -= HIT_GRAVITY;
        if (velocity.y <= -HIT_SPEED)
            velocity.y = -HIT_SPEED;
        if (velocity.y > 0) {
            grow(HIT_SCALE_STEP, HIT_MAX_SCALE);
        } else {
            updateOffer();
            shrink(HIT_SCALE_STEP);
        }
        applyVelocity();
        updatePlayers();
        if (position.y <= restY) {
            position.y = restY;
            restoreSize();
            hitDirection = Block::RIGHTWARDS;
            open();
        }
    }
    return true;
}

static inline void buyPicture(MainSave::CompletionFlags unlocked)
{
    Save::mainSave.starCoinsCollected -= ToadHouseBlock::PICTURE_PRICE;
    Save::mainSave.completion |= unlocked;
}

void ToadHouseBlock::updateOffer()
{
    if (kind != KIND_PICTURE)
        return;
    if (boughtPicture != 0 && StageScene::offerAccepted) {
        switch (boughtPicture) {
        case 1:
            buyPicture(MainSave::UNLOCKED_BG1);
            break;
        case 2:
            buyPicture(MainSave::UNLOCKED_BG2);
            break;
        case 3:
            buyPicture(MainSave::UNLOCKED_BG3);
            break;
        default:
            buyPicture(MainSave::UNLOCKED_BG4);
            break;
        }
        boughtPicture = 0;
        lockedPicture = 0;
        toadsworth->unk500 = 0;
        toadsworth->unk500 |= 1 << number;
        used = true;
        StageHUD::theme = number | StageHUD::THEME_CHANGED;
        Game::mapFlags |= Game::MAP_OFFERS_SAVE;
    }

    switch (offer) {
    case OFFER_TOO_EXPENSIVE:
        StageScene::offerPicture(0, false);
        break;
    case OFFER_PICTURE_1:
        StageScene::offerPicture(0, true);
        boughtPicture = 1;
        break;
    case OFFER_PICTURE_2:
        StageScene::offerPicture(1, true);
        boughtPicture = 2;
        break;
    case OFFER_PICTURE_3:
        StageScene::offerPicture(2, true);
        boughtPicture = 3;
        break;
    case OFFER_PICTURE_4:
        StageScene::offerPicture(3, true);
        boughtPicture = 4;
        break;
    default:
        return;
    }
    offer = OFFER_NOTHING;
}

bool ToadHouseBlock::pictureState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (introStep == 0) {
            if (findToadsworth()) {
                introStep = 1;
                if (available)
                    collider.link();
                if (number == getChosenTheme())
                    toadsworth->unk500 |= 1 << number;
            }
        } else if (checkHit()) {
            if (lockedPicture != 0) {
                s32 left = Save::getStarCoinAmount() - PICTURE_PRICE;
                if (left < 0)
                    offer = OFFER_TOO_EXPENSIVE;
                else if (lockedPicture == 1)
                    offer = OFFER_PICTURE_1;
                else if (lockedPicture == 2)
                    offer = OFFER_PICTURE_2;
                else if (lockedPicture == 3)
                    offer = OFFER_PICTURE_3;
                else
                    offer = OFFER_PICTURE_4;
                return true;
            }
            toadsworth->unk500 = 0;
            toadsworth->unk500 |= 1 << number;
            used = true;
            StageHUD::theme = number | StageHUD::THEME_CHANGED;
        } else if (!(toadsworth->unk500 & 1 << number)) {
            used = false;                   // another one was chosen
        }
    }
    return true;
}

bool ToadHouseBlock::prizeState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        timer = 0;
    } else if (updateStep != -1) {
        if (checkHit()) {
            unk4D3 = 8;
            Game::setStageCompleted();
            Game::getPlayer(Game::localPlayerID)->physicsFlag |= PlayerBase::PHYSICS_NO_DOORS;
        }
        countDown(timer);
        if (timer == 0) {
            timer = ROULETTE_TIME;
            rouletteFrame = rouletteFrame + 1 & 3;
            if (kind == KIND_ROULETTE)
                SND::playSFX(SFX_ROULETTE, &position);
        }
    }
    return true;
}

bool ToadHouseBlock::prizeIntroState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(-4);
        targetVelocity.z = 0;
        velocity.x = FX32(-2.5625);
        velocity.y = FX32(7);
        velocity.z = 0;
        accelV = FX32(-0.375);
        SND::playSFX(SFX_BLOCK_FLIES, &position);
    } else if (updateStep != -1) {
        if (introStep == PRIZE_FLY) {
            updateVerticalVelocity();
            applyMovement();
            if (velocity.y < 0 && position.y <= restY) {
                position.y = restY;
                collider.link();
                introStep = PRIZE_GROW;
            }
        } else if (introStep == PRIZE_GROW) {
            if (grow(FX32(0.125), INTRO_MAX_SCALE))
                introStep = PRIZE_SHRINK;
        } else if (introStep == PRIZE_SHRINK) {
            if (shrink(FX32(0.125)))
                introStep = PRIZE_FIND_TOADSWORTH;
        } else if (introStep == PRIZE_FIND_TOADSWORTH) {
            if (findToadsworth()) {
                introStep = PRIZE_WAIT;
                timer = kind == KIND_ROULETTE ? 60 : 10;
            }
        } else if (introStep == PRIZE_WAIT) {
            countDown(timer);
            if (timer == 0) {
                toadsworth->gameBegins = true;
                switchState(prizeFunction);
            }
        }
    }
    return true;
}

bool ToadHouseBlock::cardState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (toadsworth->gameOver) {
            toadsworth->unk500 |= 1 << number;
            switchState(usedFunction);
        } else {
            checkHit();
        }
    }
    return true;
}

bool ToadHouseBlock::cardIntroState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (introStep == CARD_FIND_TOADSWORTH) {
            if (findToadsworth()) {
                toadsworth->cardX[number] = startPosition.x;
                toadsworth->cardY[number] = startPosition.y;
                introStep = CARD_WAIT;
            }
        } else if (introStep == CARD_WAIT) {
            if (toadsworth->cardsHidden & 1 << number) {
                introStep = CARD_GROW;
                used = false;
                gatherX = toadsworth->cardX[2] + FX32(16);
            }
        } else if (introStep == CARD_GROW) {
            if (grow(FX32(0.0625), INTRO_MAX_SCALE))
                introStep = CARD_SHRINK;
        } else if (introStep == CARD_SHRINK) {
            if (shrink(FX32(0.0625)))
                introStep = CARD_WAIT_TO_GATHER;
        } else if (introStep == CARD_WAIT_TO_GATHER) {
            if (toadsworth->blocksGather)
                introStep = CARD_GATHER;
        } else if (introStep == CARD_GATHER) {
            if (flyTo(gatherX))
                introStep = CARD_WAIT_FOR_MIX;
        } else if (introStep == CARD_WAIT_FOR_MIX) {
            if (toadsworth->blocksMixed)
                introStep = CARD_GO_BACK;
        } else if (introStep == CARD_GO_BACK) {
            if (flyTo(startPosition.x))
                introStep = CARD_WAIT_FOR_GAME;
        } else if (introStep == CARD_WAIT_FOR_GAME) {
            if (toadsworth->gameBegins) {
                velocity.x = 0;
                switchState(cardFunction);
                collider.link();
            }
        }
    }
    return true;
}

// Bowser's card and the one that doubles are never the first: the player gets a 1-Up instead.
void ToadHouseBlock::dropCard()
{
    if (toadsworth == NULL)
        return;
    u32 hitBefore = toadsworth->unk500;
    toadsworth->unk500 = hitBefore | 1 << number;
    if (number == toadsworth->bowserBlock) {
        if (hitBefore != 0) {
            spawnCard(Toadsworth::CARD_BOWSER);
            toadsworth->gameOver = true;
        } else {
            toadsworth->bowserCardMoves = true;
            spawnCard(Toadsworth::CARD_ONE_UP);
        }
    } else if (number == toadsworth->threeUpBlock) {
        spawnCard(Toadsworth::CARD_THREE_UP);
    } else if (number == toadsworth->doubleBlock) {
        if (hitBefore != 0) {
            spawnCard(Toadsworth::CARD_DOUBLE);
        } else {
            toadsworth->doubleCardMoves = true;
            spawnCard(Toadsworth::CARD_ONE_UP);
        }
    } else {
        spawnCard(Toadsworth::CARD_ONE_UP);
    }
}

void ToadHouseBlock::spawnPrize(u8 card)
{
    Vec3 place = position;
    Vec3 smoke(position.x, position.y + FX32(24), position.z);
    Item::spawnSmoke(smoke);
    Actor::spawnActor(OBJECT_CARD_ITEM, card | Toadsworth::CARD_IS_PRIZE, &place, NULL, NULL, NULL);
    SND::playSFX(SFX_ITEM_OUT, &position);
}

void ToadHouseBlock::spawnCard(u8 card)
{
    Vec3 place = position;
    Vec3 smoke(position.x, position.y + FX32(24), position.z);
    Item::spawnSmoke(smoke);
    Actor::spawnActor(OBJECT_CARD_ITEM, card | number << Toadsworth::CARD_BLOCK_SHIFT, &place, NULL, NULL, NULL);
    SND::playSFX(SFX_ITEM_OUT, &position);
}

bool ToadHouseBlock::updatePlayers()
{
    if (hit == HIT_FROM_BELOW)
        bumpPlayers();
    return false;
}

bool ToadHouseBlock::checkHit()
{
    bool wasHit = false;
    s32 playerID = 0;
    if (hit == HIT_FROM_BELOW) {
        switchState(hitFromBelowFunction);
        wasHit = true;
        if (playersBelow[1] != -1)
            playerID = 1;
    }
    if (hit == HIT_GROUND_POUND) {
        switchState(hitFromAboveFunction);
        wasHit = true;
        if (playersOnTop[1] != -1)
            playerID = 1;
    }
    if (!wasHit)
        return false;
    playerSide = position.x - Game::getPlayer(playerID)->position.x < 0;
    return true;
}

bool ToadHouseBlock::updateState()
{
    if (updateFunction == NULL)
        switchState(cardIntroFunction);
    return (this->**updateFunction)();
}

bool ToadHouseBlock::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

Object* ToadHouseBlock::construct()
{
    return new ToadHouseBlock;
}
