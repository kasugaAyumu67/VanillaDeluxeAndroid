// ov010
#include "Actors/HitBlock.hpp"
#include "Actors/Item.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

enum { OBJECT_ITEM = 0x1F, OBJECT_CARD_ITEM = 0x20 };

enum CardMode {                         // of a card: bits 4 to 7 of its settings. Below CARD_HIDES, bit 0 is the direction
    CARD_HIDES = 2,                     // goes into its block
    CARD_PRIZE                          // is won at once
};

enum CardContent {                      // of a card: the lowest four bits
    CONTENT_ONE_UP_MUSHROOM,            // no card, the mushroom that one became
    CONTENT_ONE_UP,
    CONTENT_THREE_UP,
    CONTENT_DOUBLE,
    CONTENT_BOWSER,
    CONTENT_MUSHROOM,                   // prizes from here on
    CONTENT_FLOWER,
    CONTENT_BLUE_SHELL,
    CONTENT_MINI_MUSHROOM,
    CONTENT_MEGA_MUSHROOM
};

enum { CARD_DOUBLED = 0x10, CARD_ID_SHIFT = 8 };

enum { VINE_UNK100 = 0x100 };           // a setting of a vine that stands still

enum { MEGA_HEAP_SIZE = 0x80, VINE_HEAP_SIZE = 0x40 };

#define ITEM_LAYER 3
#define OUT_SPEED FX32(0.3125)
#define THROW_SPEED FX32(4)
#define BOUNCE_SPEED FX32(3)
#define BIG_BOUNCE_SPEED FX32(3.625)
#define BLOCK_MODEL_DEPTH FX32(224)
#define ENTRANCE_VINE_LENGTH FX32(128)
#define MEGA_FIRST_SCALE FX32(0.4375)

#define WRAP_WIDTH FX32(256)            // of a level that wraps around: a sprite near an edge is drawn twice

Actor* Item::spawnEntranceVine(const Vec3& position)
{
    return Actor::spawnActor(OBJECT_ITEM, ITEM_ENTRANCE_VINE, &position, NULL, NULL, NULL);
}

Actor* Item::spawnOneUp(const Vec3& position, const Vec2& velocity)
{
    Actor* item = Actor::spawnActor(OBJECT_ITEM, ITEM_ONE_UP | SETTING_DROP | SETTING_FALL | ITEM_IN_FRONT, &position, NULL, NULL,
                                    NULL);
    if (item != NULL) {
        item->velocity.x = velocity.x;
        item->velocity.y = velocity.y;
        static_cast<Item*>(item)->direction = velocity.x < 0 ? LEFT : RIGHT;
    }
    return item;
}

s32 Item::onDestroy()
{
    if (spawnItem == ITEM_MEGA_MUSHROOM)
        Game::megaMushroomExists = false;
    return 1;
}

void Item::onCleanupResources()
{
}

static inline void setModelMatrix(const Vec3& position, const Vec3s& rotation)
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
}

s32 Item::onRender()
{
    Vec3 drawn;
    Vec3s turned;
    if (renderBlock) {
        blockModel.getMaterialData(0)->texPlttBase = blockPaletteBase + blockPaletteOffsets[blockPalette];
        turned = rotation;
        drawn.x = blockPosition.x;
        drawn.y = blockPosition.y;
        drawn.z = BLOCK_MODEL_DEPTH;
        wrapPosition(drawn, &turned, true);
        setModelMatrix(drawn, turned);
        blockModel.drawAt(Game::modelMatrix, &blockScale);
    }

    if (type == TYPE_MEGA_MUSHROOM) {
        drawn = position;
        turned = rotation;
        wrapPosition(drawn, &turned, true);
        setModelMatrix(drawn, turned);
        itemModel.drawAt(Game::modelMatrix, &scale);
        return 1;
    }

    u8 flags = spriteFlags;
    u8 palette = 0;
    u8 flip = 0;
    Vec2 size(scale.x, scale.y);
    u16 picture;
    if (type == TYPE_COIN) {
        picture = coinFrames[frame];
    } else if (type == TYPE_VINE) {
        picture = vineFrames[frame];
        if (hitDirection == Block::DOWNWARDS)
            flip = OAM::FLIP_Y;
    } else {
        picture = typeFrames[type];
    }
    if (quicksandFlag)
        flags = OAM::PRIORITY_2;
    if (type == TYPE_STAR)
        palette = starPalettes[starPalette];
    drawn = position;
    wrapPosition(drawn, &turned, true);

    if (type >= TYPE_CARD_ONE_UP && type <= TYPE_CARD_BOWSER) {
        OAM::drawSprite(cardPictures[picture], drawn.x, drawn.y + FX_Mul(size.y, FX32(8)), (OAM::Flags)(flags | flip), palette,
                        ITEM_LAYER, &size, 0, NULL, OAM::SETTINGS_NONE);
        return 1;
    }
    if (type >= TYPE_CARD_MUSHROOM && type <= TYPE_CARD_MEGA_MUSHROOM) {
        OAM::drawSprite(prizePictures[picture], drawn.x, drawn.y, (OAM::Flags)flags, 0, cardLayer, &size, cardAngle, NULL,
                        OAM::SETTINGS_NONE);
        return 1;
    }
    if (type == TYPE_COIN) {
        OAM::drawSprite(Stage::anmTilesOamTable[picture], drawn.x, drawn.y + FX32(8), (OAM::Flags)(flags | flip), palette, ITEM_LAYER,
                        NULL, 0, NULL, OAM::SETTINGS_NONE);
        return 1;
    }

    fx32 middle = FX32(8);
    if (isMushroom() || type == TYPE_MEGA_MUSHROOM || type == TYPE_FLOWER) {
        if (type == TYPE_MINI_MUSHROOM)
            drawn.y -= FX32(4);
        middle = FX_Mul(size.y, FX32(8));
    }
    OAM::drawSprite(pictures[picture], drawn.x, drawn.y + middle, (OAM::Flags)(flags | flip), palette, ITEM_LAYER, &size, 0, NULL,
                    OAM::SETTINGS_NONE);
    if (Game::wrapType == Game::WRAP_STATIC) {
        bool atEdge = false;
        if (drawn.x < FX32(8)) {
            drawn.x += WRAP_WIDTH;
            atEdge = true;
        } else if (drawn.x > WRAP_WIDTH - FX32(8)) {
            drawn.x -= WRAP_WIDTH;
            atEdge = true;
        }
        if (atEdge)
            OAM::drawSprite(pictures[picture], drawn.x, drawn.y + middle, (OAM::Flags)(flags | flip), palette, ITEM_LAYER, &size, 0,
                            NULL, OAM::NO_WRAP);
    }
    return 1;
}

s32 Item::onUpdate()
{
    countDown(starTimer);
    countDown(frameTimer);
    updateState();
    updateSparkles();
    updateDespawnTimer();
    bool isVine = spawnItem == ITEM_VINE || spawnItem == ITEM_ENTRANCE_VINE;
    if (!isVine && !(type >= TYPE_CARD_MUSHROOM && type <= TYPE_CARD_MEGA_MUSHROOM))
        destroyInactive(0);
    touchedBlock = false;
    collidedPlayer = NULL;
    return 1;
}

// The model is there for the mega mushroom and the block; both get their ambient light and glow from elsewhere.
inline void Item::prepareBlockModel()
{
    NNSi_G3dModifyMatFlag(blockModel.data, true, NNS_G3D_MATFLAG_AMBIENT);
    NNSi_G3dModifyMatFlag(blockModel.data, true, NNS_G3D_MATFLAG_EMISSION);
}

inline void Item::setScale(fx32 value)
{
    scale.x = value;
    scale.y = value;
    scale.z = value;
}

inline void Item::initCollision(const CollisionMgr::Sensor& top)
{
    collisionMgr.init(this, &bottomSensor, &top, &sideSensor, NULL);
}

inline void Item::createEntranceVine()
{
    setScale(FX32(1));
    blockPosition.x = position.x;
    blockPosition.y = position.y + ENTRANCE_VINE_LENGTH;
    isEntranceVine = true;
    hitDirection = Block::UPWARDS;
    switchState(&Item::vineState);
    spriteFlags = OAM::PRIORITY_2;
    unk5CF = 0;
    actorCategory &= ~(1 << ACTOR_STAGE_ENTITY);
}

inline bool Item::createVine()
{
    if (!prepareResourcesSafe(VINE_HEAP_SIZE, Memory::gameHeapPtr))
        return false;
    prepareBlockModel();
    setScale(FX32(1));
    blockPosition.x = position.x;
    blockPosition.y = position.y + FX32(8);
    renderBlock = true;
    switchState(&Item::vineState);
    spriteFlags = OAM::PRIORITY_2;
    if (settings & SETTING_DROP) {
        updateStep = VINE_STANDS;
        unk5CF = Game::getPlayerCount() == 1 ? 0 : (settings & VINE_UNK100) >> 8;
    }
    return true;
}

inline bool Item::createMegaMushroom()
{
    if (!prepareResourcesSafe(MEGA_HEAP_SIZE, Memory::gameHeapPtr))
        return false;
    prepareBlockModel();
    Game::megaMushroomExists = true;
    centerOffset.x = 0;
    centerOffset.y = FX32(12);
    centerOffset.z = 0;
    renderBlock = true;
    blockPosition.x = position.x;
    blockPosition.y = position.y + FX32(8);
    position.y += FX32(16);
    position.z = FX32(192);
    setScale(MEGA_FIRST_SCALE);
    activeCollider.config.rect.x = 0;
    activeCollider.config.rect.y = FX32(16);
    activeCollider.config.rect.halfWidth = FX32(14);
    activeCollider.config.rect.halfHeight = FX32(16);
    activeSize.x = 416;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 64;
    renderSize.y = 64;
    collisionMgr.init(this, &bottomSensor, &megaTopSensor, &megaSideSensor, NULL);
    collisionMgr.lastPosition.x = position.x;
    if (outMode == OUT_THEN_STOP)
        movementState = WAITS_FOR_GROUND;

    if (settings & SETTING_DROP) {
        itemModel.init(ANIM_WALK, FrameCtrl::LOOPING, FX32(1), 0);
        position.y = -Stage::cameraY[playerID] - FX32(32);
        switchState(&Item::fallFromAboveState);
        renderBlock = false;
    } else if (specialDrop == DROPPED_STILL) {
        spawnBehavior = SPAWN_THROWN;
        startMoving();
        renderBlock = false;
        velocity.y = THROW_SPEED;
        velocity.x = 0;
    } else if (spawnBehavior == SPAWN_THROWN) {
        startMoving();
        renderBlock = false;
        velocity.y = THROW_SPEED;
        velocity.x = velocitiesX[direction];
    } else if (spawnBehavior == SPAWN_THROWN_UP) {
        switchState(&Item::thrownUpState);
        renderBlock = false;
        velocity.y = THROW_SPEED;
        velocity.x = velocitiesX[direction];
    } else if (spawnBehavior == SPAWN_THROWN_DOWN) {
        switchState(&Item::thrownDownState);
        renderBlock = false;
        velocity.y = -THROW_SPEED;
        velocity.x = velocitiesX[direction];
    } else {
        if (inFront) {
            position.z = FX32(64);
            renderBlock = false;
        }
        switchState(&Item::megaMushroomState);
    }
    return true;
}

// What isn't a card, vine, coin or mega mushroom.
inline void Item::createOther()
{
    if (hasFixedDrop) {
        fixedDropX = position.x - Stage::cameraX[playerID];
        switchState(&Item::fallFromAboveState);
        spriteFlags = OAM::PRIORITY_0;
    } else if (falls) {
        switchState(&Item::fallState);
        spriteFlags = OAM::PRIORITY_0;
        collisionType = COLLISION_UNK1;
        forceUpdate = true;
    } else if (settings & SETTING_DROP) {
        position.y = -Stage::cameraY[playerID] - FX32(32);
        switchState(&Item::fallFromAboveState);
        spriteFlags = OAM::PRIORITY_0;
    } else if (specialDrop == DROPPED_STILL) {
        spawnBehavior = SPAWN_THROWN;
        startMoving();
        velocity.x = 0;
        if (!fromEnemy) {
            velocity.y = THROW_SPEED;
        } else {
            velocity.y = 0;
            timer = 9;
        }
    } else if (spawnBehavior == SPAWN_BOUNCE) {
        startMoving();
        activeCollider.link();
        velocity.y = BOUNCE_SPEED;
        velocity.x = velocitiesX[direction];
    } else if (spawnBehavior == SPAWN_WAITING) {
        spriteFlags = OAM::PRIORITY_2;
        if (type == TYPE_MINI_MUSHROOM)
            position.y += FX32(4);
        if (outMode == OUT_THEN_STOP)
            movementState = WAITS_FOR_GROUND;
        switchState(&Item::waitState);
    } else if (spawnBehavior == SPAWN_THROWN) {
        startMoving();
        if (fromEnemy) {
            velocity.y = 0;
            velocity.x = 0;
            timer = 9;
        } else {
            velocity.y = THROW_SPEED;
            velocity.x = velocitiesX[direction];
        }
    } else if (spawnBehavior == SPAWN_BIG_BOUNCE) {
        startMoving();
        activeCollider.link();
        velocity.y = BIG_BOUNCE_SPEED;
        velocity.x = bounceVelocitiesX[direction];
        bigBounceTimer = 6;
        bigBounces = true;
    } else if (spawnBehavior == SPAWN_THROWN_UP) {
        switchState(&Item::thrownUpState);
        velocity.y = THROW_SPEED;
        velocity.x = velocitiesX[direction];
    } else if (spawnBehavior == SPAWN_THROWN_DOWN) {
        switchState(&Item::thrownDownState);
        velocity.y = -THROW_SPEED;
        velocity.x = velocitiesX[direction];
    } else {
        s32 mode = outMode;
        if (HitBlock::fallsOut[spawnItem] && hitDirection == Block::DOWNWARDS)
            mode = OUT_THEN_STOP;
        if (mode == OUT_THEN_STOP) {
            targetY = position.y - FX32(16);
            velocity.y = -OUT_SPEED;
            movementState = WAITS_FOR_GROUND;
            if (type == TYPE_MINI_MUSHROOM)
                targetY = position.y - FX32(12);
            switchState(&Item::comeOutDownState);
        } else {
            targetY = position.y + FX32(16);
            velocity.y = OUT_SPEED;
            if (type == TYPE_MINI_MUSHROOM)
                position.y += FX32(4);
            switchState(&Item::comeOutUpState);
        }
    }
}

s32 Item::onCreate()
{
    activeCollider.init(this, acConfig, 0xFF);
    frameTimer = 0;
    frame = 0;
    starTimer = 0;
    starPalette = 0;
    movementState = MOVES;
    spriteFlags = OAM::PRIORITY_2;
    renderBlock = false;
    bigBounceTimer = 0;
    bigBounces = false;
    cardLayer = 0;
    cardAngle = 0;
    despawnTimer = 0;
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    setScale(FX32(1));
    blockScale.x = FX32(1);
    blockScale.y = FX32(1);
    blockScale.z = FX32(1);
    activeSize.x = 416;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 32;
    renderSize.y = 32;

    u32 bits = settings;
    if (id == OBJECT_CARD_ITEM) {
        if ((bits >> 4 & 0xF) >= CARD_PRIZE)
            createPrizeCard();
        else
            createCard();
        return 1;
    }

    spawnItem = (SpawnItem)(bits & SETTING_ITEM);
    direction = settings >> ITEM_DIRECTION_SHIFT;
    fromEnemy = bits & SETTING_FROM_ENEMY;
    falls = bits & SETTING_FALL;
    hasFixedDrop = bits & SETTING_FIXED_DROP;
    spawnBehavior = bits >> SETTING_BEHAVIOR_SHIFT & 7;
    specialDrop = bits >> SETTING_SPECIAL_DROP_SHIFT & 0xF;
    playerID = bits >> ITEM_PLAYER_SHIFT & 3;
    outMode = bits >> SETTING_OUT_MODE_SHIFT & 3;
    hitDirection = bits >> SETTING_HIT_DIRECTION_SHIFT & 3;
    inFront = (bits & ITEM_IN_FRONT) != 0;
    if (inFront)
        spriteFlags = OAM::PRIORITY_1;
    type = TYPE_MUSHROOM;
    collidedPlayer = NULL;
    collidedPlayerID = -1;
    touchedBlock = false;
    sparkleTimer = 0;
    properties = SPLASHES;
    flowerStep = 0;
    flowerTimer = 100;
    isEntranceVine = false;
    isComingOut = true;
    triggered = false;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    if (spawnItem == ITEM_VINE || spawnItem == ITEM_ENTRANCE_VINE)
        initCollision(tallTopSensor);
    else
        initCollision(topSensor);
    collisionMgr.lastPosition.x = position.x;

    if (spawnItem == ITEM_MUSHROOM_FLOWER) {
        s32 powerup = Game::getPlayer(playerID)->currentPowerup;
        if (powerup == POWERUP_SUPER || powerup == POWERUP_SHELL || powerup == POWERUP_FIRE)
            type = TYPE_FLOWER;
    } else if (spawnItem == ITEM_STAR) {
        type = TYPE_STAR;
    } else if (spawnItem == ITEM_MEGA_MUSHROOM) {
        type = TYPE_MEGA_MUSHROOM;
    } else if (spawnItem == ITEM_BLUE_SHELL) {
        type = TYPE_BLUE_SHELL;
    } else if (spawnItem == ITEM_ONE_UP) {
        type = TYPE_ONE_UP;
    } else if (spawnItem == ITEM_VINE || spawnItem == ITEM_ENTRANCE_VINE) {
        type = TYPE_VINE;
    } else if (spawnItem == ITEM_FLOWER) {
        type = TYPE_FLOWER;
    } else if (spawnItem == ITEM_MINI_MUSHROOM) {
        type = TYPE_MINI_MUSHROOM;
        centerOffset.x = FX32(1);
        centerOffset.y = FX32(5);
        centerOffset.z = 0;
        activeCollider.config.rect.x = FX32(1);
        activeCollider.config.rect.y = FX32(5);
        activeCollider.config.rect.halfWidth = FX32(6);
        activeCollider.config.rect.halfHeight = FX32(5);
    } else if (spawnItem == ITEM_COIN || spawnItem == ITEM_MULTI_COIN || spawnItem == ITEM_UNK19 || spawnItem == ITEM_UNK20) {
        type = TYPE_COIN;
        position.y += FX32(16);
        targetY = position.y + FX32(16);
        switchState(&Item::coinState);
        return 1;
    }
    if (isMushroom())
        wobbleStep = 0;
    blockPalette = StageLayout::getObjectPalette(viewID);

    if (spawnItem == ITEM_ENTRANCE_VINE)
        createEntranceVine();
    else if (spawnItem == ITEM_VINE)
        return createVine();
    else if (spawnItem == ITEM_MEGA_MUSHROOM)
        return createMegaMushroom();
    else
        createOther();
    return 1;
}

void Item::createPrizeCard()
{
    u32 content = settings & 0xF;
    spawnItem = (SpawnItem)content;
    if (content == CONTENT_MUSHROOM)
        type = TYPE_CARD_MUSHROOM;
    else if (content == CONTENT_FLOWER)
        type = TYPE_CARD_FLOWER;
    else if (content == CONTENT_BLUE_SHELL)
        type = TYPE_CARD_BLUE_SHELL;
    else if (content == CONTENT_MINI_MUSHROOM)
        type = TYPE_CARD_MINI_MUSHROOM;
    else
        type = TYPE_CARD_MEGA_MUSHROOM;
    scale.x = FX32(0.5);
    scale.y = FX32(0.5);
    prizeID = content - CONTENT_MUSHROOM;
    position.y += FX32(16);
    targetY = position.y + FX32(48);
    cardLayer = 2;
    switchState(&Item::prizeCardState);
}

void Item::createCard()
{
    u32 bits = settings;
    u32 content = bits & 0xF;
    spawnItem = (SpawnItem)content;
    if (content == CONTENT_ONE_UP_MUSHROOM)
        type = TYPE_ONE_UP;
    else if (content == CONTENT_ONE_UP)
        type = TYPE_CARD_ONE_UP;
    else if (content == CONTENT_THREE_UP)
        type = TYPE_CARD_THREE_UP;
    else if (content == CONTENT_DOUBLE)
        type = TYPE_CARD_DOUBLE;
    else
        type = TYPE_CARD_BOWSER;

    if (content != CONTENT_ONE_UP_MUSHROOM) {
        cardID = bits >> CARD_ID_SHIFT & 0xF;
        if ((bits >> 4 & 0xF) == CARD_HIDES) {
            switchState(&Item::cardHideState);
            return;
        }
        position.y += FX32(16);
        isDoubled = bits & CARD_DOUBLED;
        targetY = position.y + (isDoubled ? FX32(32) : FX32(16));
        switchState(&Item::cardRiseState);
        return;
    }
    wobbleStep = 0;
    spawnItem = ITEM_ONE_UP;
    initCollision(topSensor);
    collisionMgr.lastPosition.x = position.x;
    startMoving();
    activeCollider.link();
    spawnBehavior = SPAWN_BIG_BOUNCE;
    direction = bits >> 4 & 1;
    velocity.y = BIG_BOUNCE_SPEED;
    velocity.x = cardVelocitiesX[(u8)Net::getRandomBelow(3)][direction];
}
