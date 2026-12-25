// ov090
#include "Actors/BouncyMushroom.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Mi.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum {
    SFX_BOUNCE = 0x15D,
    SFX_BOUNCE_HIGH = 0x15E
};

#define SURFACE_HEIGHT FX32(12)         // above the stem's end
#define HALF_WIDTH FX32(52)
#define LEDGE_WIDTH FX32(4)

#define BOUNCE_FORCE FX32(4)
#define HIGH_BOUNCE_FORCE FX32(4.75)

enum {
    BOUNCE_DURATION = 16,
    JUMP_TIME = 5                       // to press the jump button for a high one
};

#define FULL_SWING FX32(4)
#define SWING_LOSS FX32(0.0625)         // in a frame
#define SWING_STEP 0x2000

const ActorProfile BouncyMushroom::profile = { BouncyMushroom::construct, 0xC2, 0xF0, BouncyMushroom::loadResources };

s32 BouncyMushroom::onDestroy()
{
    platform.unlink();
    return 1;
}

s32 BouncyMushroom::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(pictureOrigin, bulge);
    return 1;
}

bool BouncyMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    swingAngle += SWING_STEP;
    swing -= SWING_LOSS;
    if (swing < 0)
        swing = 0;
    updateBulge();
    bouncePlayers();
    platform.follow();
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        PlayerBounce& bounce = bounces[i];
        if (bounce.timer == 0)
            continue;
        Player* player = Game::getPlayer(i);
        if (player == NULL)
            continue;
        if (player->getJumpKeyPressed())
            bounce.jumps = true;
        bounce.timer--;
        if (bounce.timer == 0 && bounce.jumps) {
            player->doTallJump(HIGH_BOUNCE_FORCE, BOUNCE_DURATION, false, true, 0);
            SND::playSFX(SFX_BOUNCE_HIGH, &position);
        }
    }
    return true;
}

s32 BouncyMushroom::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    switch ((settings & SETTING_PLACE) >> 4) {
    case 1:
        position.x -= FX32(8);
        break;
    case 2:
        position.x += FX32(8);
        break;
    }
    fx32 length = ((settings & SETTING_HEIGHT) + 1) * FX32(16) + FX32(4);
    position.y -= length;
    pictureOrigin.x = position.x;
    pictureOrigin.y = position.y;
    pictureOrigin.z = position.z;
    pictureOrigin.y += length >> 1;

    fx32 right = HALF_WIDTH;
    fx32 left = -HALF_WIDTH;
    u16 flags = Platform::CATCH_FALLEN_THROUGH;
    if (settings & SETTING_LEDGE_RIGHT) {
        flags |= Platform::LEDGE_RIGHT;
        right -= LEDGE_WIDTH;
    }
    if (settings & SETTING_LEDGE_LEFT) {
        flags |= Platform::LEDGE_LEFT;
        left += LEDGE_WIDTH;
    }
    fx32 middle = length >> 1;
    platform.init(this, 0, middle, middle + SURFACE_HEIGHT, right, left, 0, 0, NULL);
    platform.flags = flags;
    platform.link();
    picture.setup(length);
    MI_CpuClear32(bounces, sizeof(bounces));
    swing = 0;
    swingAngle = 0;
    updateBulge();
    bouncePlayers();
    platform.follow();
    return 1;
}

void BouncyMushroom::bouncePlayers()
{
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        Player* player = (Player*)manager->owner;
        if (player->actorType != ACTOR_PLAYER)
            continue;
        s8 playerID = player->linkedPlayerID;
        if ((u32)playerID >= Game::PLAYER_MAX)
            continue;
        PlayerBounce& bounce = bounces[playerID];
        if (player->actionFlag & Player::ACTION_SPINNING) {
            bounce.timer = 0;
            SND::playSFX(SFX_BOUNCE_HIGH, &position);
        } else {
            bounce.timer = JUMP_TIME;
            bounce.jumps = player->getBufferedJumpPressed() ? true : false;
            SND::playSFX(SFX_BOUNCE, &position);
        }
        player->doTallJump(BOUNCE_FORCE, BOUNCE_DURATION, false, true, 0);
        swing = FULL_SWING;
        swingAngle = 0;
    }
}

void BouncyMushroom::updateBulge()
{
    bulge = FX_Mul(swing, -FX_Sin(swingAngle));
}

bool BouncyMushroom::onPrepareResources()
{
    return picture.load();
}

bool BouncyMushroom::loadResources()
{
    BouncyMushroomPicture::loadFiles();
    return resetDepth();
}

Object* BouncyMushroom::construct()
{
    return new BouncyMushroom;
}
