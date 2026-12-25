// ov042
#include "Actors/BulletBillSpawner.hpp"
#include "Actors/BulletBill.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    GROUP_TIME = 160,               // from one group to the next
    WARNING_TIME = 30               // the shot is heard before the bullet comes
};

#define BULLET_Z FX32(128)

const fx32 BulletBillSpawner::spawnOffsetsX[8] = {
    FX32(-16), FX32(256), FX32(64), FX32(192), FX32(256), FX32(-16), FX32(-16), FX32(256)
};
const fx32 BulletBillSpawner::spawnOffsetsY[8] = {
    FX32(32), FX32(128), FX32(-16), FX32(216), FX32(80), FX32(-16), FX32(152), FX32(152)
};

const BulletBillSpawner::StateFunction BulletBillSpawner::straightFunction = &BulletBillSpawner::straightState;
const BulletBillSpawner::StateFunction BulletBillSpawner::mainFunction = &BulletBillSpawner::mainState;
const BulletBillSpawner::StateFunction BulletBillSpawner::diagonalFunction = &BulletBillSpawner::diagonalState;

const ActorProfile BulletBillSpawner::profile = { construct, 0x3A, 0x48, loadResources };

// first and end are of spawnOffsetsX: the bullets fly into the screen from there.
inline void BulletBillSpawner::spawnAround(u8 first, u8 end)
{
    Vec3 place(0, 0, 0);
    for (u8 i = first; i < end; i++) {
        place.x = Stage::cameraX[playerID] + spawnOffsetsX[i];
#ifdef NSMB_PC
        if (spawnOffsetsX[i] >= FX32(256))              // from the sides of a wide view as well
            place.x += PC_playerViewWidth(playerID) - FX32(256);
        else if (spawnOffsetsX[i] >= 0)
            place.x += PC_viewSide(playerID);
#endif
        place.z = BULLET_Z;
        place.y = -(Stage::cameraY[playerID] + spawnOffsetsY[i]);
        spawnActor(BulletBill::BULLET_BILL, BulletBill::ROTATED + i, &place, NULL, NULL, NULL);
        SND::playSFX(BulletBill::SFX_SHOT, &place);
    }
}

s32 BulletBillSpawner::onUpdate()
{
    updateState();
    leaveWithView();
    return true;
}

void BulletBillSpawner::leaveWithView()
{
    if (Game::getPlayerCount() == 1) {
        if (Game::getPlayer(Net::localAid)->viewID != viewID)
            destroy(true);
        return;
    }
    u8 view0 = Game::getPlayer(0)->viewID;
    u8 view1 = Game::getPlayer(1)->viewID;
    if (view0 != viewID && view1 != viewID)
        destroy(true);
}

s32 BulletBillSpawner::onCreate()
{
    y = position.y;
    heightMode = settings & SETTING_HEIGHT_MODE;
    heightRange = settings >> SETTING_HEIGHT_RANGE_SHIFT & 0xF;
    if (heightRange == 0)
        heightRange = 1;
    zoneID = settings >> SETTING_ZONE_SHIFT;
    unk40A = settings >> SETTING_UNK_SHIFT & 0xF;
    visible = false;
    collisionType = COLLISION_UNK1;
    switchState(mainFunction);
    return true;
}

bool BulletBillSpawner::diagonalState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = 8;
    } else if (updateStep != -1) {
        if (isPlayerInRange()) {
            if (timer != 0) {
                timer--;
            } else {
                timer = GROUP_TIME;
                spawnAround(4, 8);
            }
        }
    }
    return true;
}

bool BulletBillSpawner::straightState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = 8;
    } else if (updateStep != -1) {
        if (isPlayerInRange()) {
            if (timer != 0) {
                timer--;
            } else {
                timer = GROUP_TIME;
                spawnAround(0, 4);
            }
        }
    }
    return true;
}

bool BulletBillSpawner::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = WARNING_TIME + 1;
    } else if (updateStep != -1) {
        const Player& player = *Game::getLocalPlayer();
        if (isInZone(player)) {
            countDown(timer);
            if (timer == WARNING_TIME) {
                s32 screen = player.linkedPlayerID;
                Vec3 place(Stage::cameraX[screen] + Stage::cameraWidth[screen] + FX32(64), player.position.y, 0);
                SND::playSFX(BulletBill::SFX_SHOT, &place);
            }
            if (timer == 0) {
                timer = (getRandom() >> 16 & 0x3F) + 240;
                spawnBulletBill(player);
            }
        }
    }
    return true;
}

void BulletBillSpawner::spawnBulletBill(const Player& player)
{
    Vec3 place(0, 0, BULLET_Z);
    s32 screen = player.linkedPlayerID;
    place.x = Stage::cameraX[screen] + Stage::cameraWidth[screen] + FX32(8);
    if (heightMode == HEIGHT_RANDOM)
        place.y = (((getRandom() >> 18 & 0x7F) + 32) << 12) - Stage::cameraY[screen];       // above the screen
    else if (heightMode == HEIGHT_OF_PLAYER)
        place.y = player.getCenterY();
    else
        place.y = y + (Net::getRandomBelow(heightRange) << 12) - FX32(8);
    spawnActor(BulletBill::BULLET_BILL, BulletBill::ROTATED_LEFT, &place, NULL, NULL, NULL);
}

bool BulletBillSpawner::isInZone(const Player& player) const
{
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    const Vec3& place = player.position;
    return zone.x <= place.x && place.x <= zone.x + zone.width
        && zone.y >= place.y && place.y >= zone.y - zone.height;
}

bool BulletBillSpawner::isPlayerInRange()
{
    if (Game::getPlayerCount() == 1) {
        fx32 x = Game::getLocalPlayer()->position.x;
        return left <= x && right >= x;
    }
    Player& player1 = *Game::getPlayer(1);
    Player& player0 = *Game::getPlayer(0);
    if (left <= player0.position.x && right >= player0.position.x) {
        playerID = player0.linkedPlayerID;
        return true;
    }
    if (left <= player1.position.x && right >= player1.position.x) {
        playerID = player1.linkedPlayerID;
        return true;
    }
    return false;
}

bool BulletBillSpawner::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    return (this->**updateFunction)();
}

bool BulletBillSpawner::switchState(const StateFunction& function)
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

bool BulletBillSpawner::loadResources()
{
    BulletBill::loadResources();
    return true;
}

Object* BulletBillSpawner::construct()
{
    return new BulletBillSpawner;
}
