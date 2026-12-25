// ov054
#include "Actors/TileGod.hpp"
#include "Game/Block.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Sound/SND.hpp"

enum { PIECES_BRICK, PIECES_STONE, PIECES_WOOD };
enum { NOBODY = 3 };                        // instead of a player's number

const TileGod::StateFunction TileGod::mainFunction = &TileGod::mainState;

const u16 TileGod::tileIDTable[BLOCK_TYPE_COUNT] = {
    0x84, StageLayout::REPLACE_WITH_BRICK, 0x10, 0x81, 0x14, StageLayout::REPLACE_WITH_NOTHING
};
const ActorProfile TileGod::profile = { TileGod::construct, 0xCE, 0x78, NULL };

bool TileGod::updateMain()
{
    updateState();
    if (!keepActive)
        destroyInactive(0);
    return true;
}

s32 TileGod::onCreate()
{
    u32 bits = settings;
    tilesHeight = bits & SETTING_HEIGHT;
    tilesWidth = bits >> SETTING_WIDTH_SHIFT & 0xF;
    blockType = bits >> SETTING_BLOCK_SHIFT & 0xF;
    patternType = bits >> SETTING_PATTERN_SHIFT & 0xF;
    singleUse = bits >> SETTING_SINGLE_USE_SHIFT & 0xF;
    keepActive = false;
    collisionType = COLLISION_UNK1;
    if (tilesWidth == 0)
        tilesWidth++;
    if (tilesHeight == 0)
        tilesHeight++;
    createFirst = bits >> SETTING_CREATE_FIRST_SHIFT & 0xF;

    prevEventMask = Stage::spawningEvents & Stage::events;
    if (prevEventMask != 0) {
        if (!createFirst) {
            updateTiles(false, true);
        } else {
            updateTiles(true, true);
            keepActive = true;
        }
        if (singleUse)
            return 0;
    }
    switchState(mainFunction);
    return 1;
}

bool TileGod::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        EventMask current = eventMask & Stage::events;
        if (current != prevEventMask) {
            bool isOn = current != 0;
            updateTiles(createFirst ? isOn : !isOn, false);
            keepActive = isOn;
            prevEventMask = current;
            if (singleUse)
                Base::destroy();
        }
    }
    return true;
}

void TileGod::updateTiles(bool create, bool silent)
{
    u16 left = position.x >> 12 & 0xFFF0;       // in pixels, y downwards
    u16 y = -(position.y >> 12) & 0xFFF0;
    u16 isTile = true;
    u16 isRowsFirst = true;
    if (patternType == PATTERN_REVERSE_CHECKERBOARD) {
        isTile = false;
        isRowsFirst = false;
    }
    u16 tile = create ? tileIDTable[blockType] : StageLayout::REPLACE_WITH_NOTHING;

    for (u16 row = 0; row < tilesHeight; row++) {
        u16 x = left;
        for (u16 column = 0; column < tilesWidth; column++) {
            if (isTile) {
                Stage::stageLayout->changeTile(x, y, tile);
                if (!silent) {
                    if (!create) {
                        if (blockType != BLOCK_BLUE_COIN) {
                            u16 pieces = PIECES_BRICK;
                            if (blockType == BLOCK_WOOD)
                                pieces = PIECES_WOOD;
                            if (blockType == BLOCK_STONE)
                                pieces = PIECES_STONE;
                            Block::spawnPieces(x << 12, -y << 12, Block::UPWARDS, 1, ACTOR_NORMAL, NOBODY, pieces);
                        }
                    } else {
                        Vec3 center((x + 8) << 12, -(y + 8) << 12, position.z);
                        if (blockType != BLOCK_BLUE_COIN) {
                            CollisionMgr::getLiquidCollision(center.x, center.y, NULL, -1);     // for nothing
                            Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, center);
                            Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, center);
                            Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, center);
                        }
                        SND::playSFX(SFX_HIT, &center);
                    }
                }
            }
            if (patternType != PATTERN_SOLID)
                isTile ^= 1;
            x += 16;
        }
        if (patternType != PATTERN_SOLID) {
            isTile = isRowsFirst ^ 1;
            isRowsFirst = isTile;
        }
        y += 16;
    }
}

void TileGod::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    (this->**updateFunction)();
}

bool TileGod::switchState(const StateFunction& function)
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

Object* TileGod::construct()
{
    return new TileGod;
}
