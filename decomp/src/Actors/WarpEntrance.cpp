// ov054
#include "Actors/WarpEntrance.hpp"
#include "Actors/Timer.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/FadeMask.hpp"
#include "Graphics/Fader.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"

enum { WARP_TIME = 10, CANNON_WARP_TIME = 88 };

const WarpEntrance::StateFunction WarpEntrance::mainFunction = &WarpEntrance::mainState;

const AcConfig WarpEntrance::acConfig = {
    { 0, 0, FX32(16), FX32(16) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, AC_ALL_ATTACKS, 0, NULL
};
const ActorProfile WarpEntrance::profile = { WarpEntrance::construct, 0x57, 0x6E, NULL };

s32 WarpEntrance::onRender()
{
    return 1;
}

bool WarpEntrance::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 WarpEntrance::onCreate()
{
    entranceID = settings & SETTING_ENTRANCE;
    stageArea = settings >> SETTING_AREA_SHIFT & 0xF;
    height = settings >> SETTING_HEIGHT_SHIFT & 0xF;
    width = settings >> SETTING_WIDTH_SHIFT & 0xF;
    kind = settings >> SETTING_KIND_SHIFT & 3;
    slidesDown = settings >> SETTING_SLIDES_SHIFT & 1;
    letsMegaIn = settings >> SETTING_MEGA_SHIFT & 0xF;
    atOnce = settings >> SETTING_AT_ONCE_SHIFT & 0xF;
    timer = 0;
    way = WAY_UNSET;
    warpStep = WARP_WAITS;
    width++;
    height++;
    box.halfWidth = width * FX32(8);
    box.halfHeight = height * FX32(8);
    box.x = box.halfWidth;
    box.y = -box.halfHeight;
    activeCollider.init(this, acConfig, 0);
    activeCollider.config.rect = box;
    activeCollider.link();
    switchState(mainFunction);
    return 1;
}

inline bool WarpEntrance::isOpen() const
{
    if (events.first == 0 && events.second == 0)
        return true;
    return (Stage::events & eventMask) != 0;
}

bool WarpEntrance::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1 && isOpen()) {
        if (warpStep == WARP_WAITS) {
            updateWarpTrigger();
        } else if (warpStep == WARP_BEGINS) {
            countDown(timer);
            if (way == WAY_FROM_CANNON && timer == WARP_TIME) {
                Vec3 place = player->position;
                if (!atOnce)
                    SND::playSFXUnique(SFX_CHANGE_SMALL, &place);
            }
            if (timer == 1)
                warpPlayer(player);
        }
    }
    return true;
}

// Everything stands still but the player and this object.
inline void WarpEntrance::beginWarp(Player& player)
{
    player.enterTransition(true);
    actorCategory &= ~(1 << ACTOR_STAGE_ENTITY);
    Stage::requests |= Stage::REQUEST_LOCK_PLAYER_0;
}

bool WarpEntrance::updateWarpTrigger()
{
    u16 isTouched = activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER);
    if (!isTouched)
        return false;
    Player* touching = activeCollider.getPlayer();
    if (!letsMegaIn && touching->currentPowerup == POWERUP_MEGA)
        return false;
    if (kind == KIND_CLIMBING && !(touching->actionFlag & PlayerBase::ACTION_CLIMBING))
        return false;
    if (touching->transitioningFlag)
        return false;

    if (kind != KIND_WAITS && atOnce) {
        warpStep = WARP_DONE;
        beginWarp(*touching);
        warpPlayer(player);                 // nobody has set it: it should be the one that touches it
        return true;
    }
    if (touching->mainState == &Player::shootCannonState) {
        if (way == WAY_UNSET) {
            timer = CANNON_WARP_TIME;
            way = WAY_FROM_CANNON;
            warpStep = WARP_BEGINS;
            player = touching;
            beginWarp(*touching);
        }
    } else if (way == WAY_UNSET) {
        timer = WARP_TIME;
        way = WAY_NORMAL;
        warpStep = WARP_BEGINS;
        player = touching;
        beginWarp(*touching);
        Vec3 place = touching->position;
        SND::playSFXUnique(SFX_CHANGE_SMALL, &place);
    }
    return true;
}

void WarpEntrance::warpPlayer(Player* player)
{
    Entrance::setTargetArea(entranceID, stageArea);
    if (slidesDown) {
        Game::fader.fadeMaskShape[player->linkedPlayerID] = FadeMask::SLIDE_DOWN;
        Entrance::transitionFlags[player->linkedPlayerID] |= TRANSITION_FROM_MAIN_SCREEN;
    }
    if (stageArea != 0) {
        Entrance::switchArea();
    } else {
        Entrance::setSpawnEntrance(Entrance::targetEntranceID, player->linkedPlayerID);
        player->doWarpZoneTransition();
    }
}

bool WarpEntrance::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    return (this->**updateFunction)();
}

bool WarpEntrance::switchState(const StateFunction& function)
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

Object* WarpEntrance::construct()
{
    return new WarpEntrance;
}
