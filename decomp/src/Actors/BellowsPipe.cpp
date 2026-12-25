// ov059
#include "Actors/BellowsPipe.hpp"
#include "Actors/Bellows.hpp"
#include "Actors/Cork.hpp"
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

enum { PIPE_PARTS = 8 };                    // what the pipe without its mouth is drawn in
#define PIPE_HEIGHT FX32(32)
#define PIPE_RADIUS FX32(16)
#define MOUTH_HEIGHT FX32(16)
#define PART_HEIGHT (PIPE_HEIGHT / PIPE_PARTS)
#define PART_ANGLE (0x8000 / PIPE_PARTS)    // half a sine from its lower end to the mouth

#define VERTEX_SCALE FX32(16)
#define TO_VERTEX(x) ((x) >> 4)

enum { PUMP_FRAMES = 20, CORK_FRAMES = 10 };

#define PUMP_SPEED FX32(0.125)
#define HARD_PUMP_SPEED FX32(0.375)
#define SHRINK_SPEED FX32(2)
#define FULL_SWELLING FX32(12.5)            // where the cork goes

#define CORK_Y FX32(48)
#define PIPE_ENTRANCE_Y FX32(48)
#define PLAYER_Z FX32(-128)                 // behind the pipe

const ActorProfile BellowsPipe::profile = { BellowsPipe::construct, 0xCC, 0xFB, BellowsPipe::loadResources };

void SwellingPipe::render(const Vec3& position)
{
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(VERTEX_SCALE, VERTEX_SCALE, VERTEX_SCALE);
    fx32 currentSwelling = swelling;
    G3_MaterialColorDiffAmb(getColor(currentSwelling), 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    draw(currentSwelling);
}

fx32 SwellingPipe::setSwelling(fx32 swelling_)
{
    fx32 newStretch = FX_Mul((swelling_ >> 1) + PIPE_HEIGHT, FX32(1) / 32);
    swelling = swelling_;
    stretch = newStretch;
    return FX_Mul(newStretch, PIPE_HEIGHT);
}

inline SwellingPipe::Ring SwellingPipe::getRing(s32 part, fx32 swelling_) const
{
    Ring ring;
    ring.y = TO_VERTEX(FX_Mul(part * PART_HEIGHT, stretch));
    ring.radius = TO_VERTEX(PIPE_RADIUS) + TO_VERTEX(FX_Mul(swelling_, FX_Sin(part * PART_ANGLE)));
    return ring;
}

// texture: of the left half. first: nothing has set z yet.
inline void SwellingPipe::drawPart(const Ring& from, const Ring& to, fx32 textureFrom, fx32 textureTo, u32 texture,
                                   bool first) const
{
    G3_TexImageParam(textures[texture].textureParams);
    G3_TexPlttBase(textures[texture].paletteParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, textureFrom);
    if (first)
        G3_Vtx(-from.radius, from.y, 0);
    else
        G3_VtxXY(-from.radius, from.y);
    G3_TexCoord(FX32(16), textureFrom);
    G3_VtxXY(0, from.y);
    G3_TexCoord(FX32(16), textureTo);
    G3_VtxXY(0, to.y);
    G3_TexCoord(0, textureTo);
    G3_VtxXY(-to.radius, to.y);
    G3_End();

    texture += TEXTURE_RIGHT;
    G3_TexImageParam(textures[texture].textureParams);
    G3_TexPlttBase(textures[texture].paletteParams);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, textureFrom);
    G3_VtxXY(0, from.y);
    G3_TexCoord(FX32(16), textureFrom);
    G3_VtxXY(from.radius, from.y);
    G3_TexCoord(FX32(16), textureTo);
    G3_VtxXY(to.radius, to.y);
    G3_TexCoord(0, textureTo);
    G3_VtxXY(0, to.y);
    G3_End();
}

void SwellingPipe::draw(fx32 swelling_) const
{
    Ring from;
    from.y = 0;
    from.radius = TO_VERTEX(PIPE_RADIUS);
    fx32 textureFrom = PIPE_HEIGHT;
    for (s32 i = 0; i < PIPE_PARTS; i++) {
        Ring to = getRing(i + 1, swelling_);
        fx32 textureTo = textureFrom - PART_HEIGHT;
        drawPart(from, to, textureFrom, textureTo, TEXTURE_LEFT, i == 0);
        from = to;
        textureFrom = textureTo;
    }

    Ring mouth;
    mouth.y = from.y;
    mouth.radius = TO_VERTEX(PIPE_RADIUS);
    Ring mouthEnd;
    mouthEnd.y = from.y + TO_VERTEX(MOUTH_HEIGHT);
    mouthEnd.radius = TO_VERTEX(PIPE_RADIUS);
    drawPart(mouth, mouthEnd, MOUTH_HEIGHT, 0, TEXTURE_LEFT_MOUTH, false);
}

u16 SwellingPipe::getColor(fx32 swelling_) const
{
    s32 greenAndBlue = 31 + (swelling_ * -31 >> 16);
    return GX_RGB(31, greenAndBlue, greenAndBlue);
}

s32 BellowsPipe::onDestroy()
{
    collider.unlink();
    if (cork != NULL)
        cork->Base::destroy();
    if (bellows != NULL)
        bellows->Base::destroy();
    return 1;
}

s32 BellowsPipe::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    pipe.render(position);
    return 1;
}

bool BellowsPipe::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState();
    Vec2 topLeft(collider.originPoint.x, pipe.setSwelling(swelling) + MOUTH_HEIGHT);
    Vec2 bottomRight(collider.endPoint.x, collider.endPoint.y);
    collider.initRect(topLeft, bottomRight, NULL);
    collider.updatePosition();
    return true;
}

// A distance in tiles, 5 bits with a sign.
static inline fx32 toDistance(u32 tiles)
{
    return ((s32)(tiles << 27) >> 27) * TILE_SIZE;
}

s32 BellowsPipe::onCreate()
{
    cork = NULL;
    bellows = NULL;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = 0;

    Vec3 corkPosition(position.x + FX32(1), position.y + CORK_Y, position.z - FX32(16));
    cork = static_cast<Cork*>(spawnActor(Cork::CORK_ID, 0, &corkPosition, NULL, NULL, NULL));
    if (cork == NULL)
        return 0;

    // From the edge of the pipe to that of the bellows.
    fx32 distanceX = toDistance((settings & SETTING_BELLOWS_X) >> 4);
    distanceX += distanceX < 0 ? -FX32(32) : FX32(48);
    fx32 distanceY = toDistance((settings & SETTING_BELLOWS_Y) >> 12);
    Vec3 bellowsPosition(position.x + distanceX, position.y + distanceY, position.z);
    bellows = static_cast<Bellows*>(spawnActor(Bellows::BELLOWS_ID, 0, &bellowsPosition, NULL, NULL, NULL));
    if (bellows == NULL)
        return 0;

    targetEntrance = settings & SETTING_ENTRANCE;
    targetArea = (settings & SETTING_AREA) >> 20;
    swelling = 0;
    collider.initEx(this, -PIPE_RADIUS, pipe.setSwelling(swelling) + MOUTH_HEIGHT, PIPE_RADIUS, 0, NULL, NULL, NULL,
                    TILE_EMPTY, LAYER_FRONT, NULL);
    collider.link();
    updateFunction = NULL;
    switchState(&BellowsPipe::waitState, NULL);
    return 1;
}

bool BellowsPipe::openState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1 && findPlayer()) {
        Player* enteringPlayer = player;
        enteringPlayer->enterPipeDown(Vec3(position.x, position.y + PIPE_ENTRANCE_Y, PLAYER_Z));
        Entrance::setTargetArea(targetEntrance, targetArea);
        Entrance::setSpawnEntrance(Entrance::targetEntranceID, enteringPlayer->linkedPlayerID);
    }
    return true;
}

bool BellowsPipe::shootState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        bellows->Base::destroy();
        bellows = NULL;
        cork->switchState(&Cork::flyState, NULL);
        cork = NULL;
        Vec3 mouth(position.x, position.y + collider.originPoint.y, position.z + FX32(1));
        VecFx16 up;
        up.x = FX_Cos(0x4000);
        up.y = FX_Sin(0x4000);
        up.z = 0;
        Particle::Handler::createParticleAxis(Particle::CANNON_SMOKE_1, mouth, &up);
        Particle::Handler::createParticleAxis(Particle::CANNON_SMOKE_2, mouth, &up);
    } else if (updateStep != -1) {
        swelling -= SHRINK_SPEED;
        if (swelling <= 0) {
            swelling = 0;
            switchState(&BellowsPipe::openState, NULL);
        }
    }
    return true;
}

bool BellowsPipe::pumpState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        pumpTimer = PUMP_FRAMES;
    } else if (updateStep != -1) {
        if (pumpTimer <= CORK_FRAMES)
            cork->position.y += pumpSpeed << 1;
        swelling += pumpSpeed;
        if (swelling >= FULL_SWELLING)
            switchState(&BellowsPipe::shootState, NULL);
        else if (--pumpTimer == 0)
            switchState(&BellowsPipe::waitState, NULL);
    }
    return true;
}

bool BellowsPipe::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        bellows->pumpFlags &= ~(Bellows::PUMPED | Bellows::PUMPED_HARD);
    } else if (updateStep != -1) {
        u32 pumpFlags = bellows->pumpFlags;
        if (pumpFlags & Bellows::PUMPED) {
            pumpSpeed = PUMP_SPEED;
            switchState(&BellowsPipe::pumpState, NULL);
        } else if (pumpFlags & Bellows::PUMPED_HARD) {
            pumpSpeed = HARD_PUMP_SPEED;
            switchState(&BellowsPipe::pumpState, NULL);
        }
    }
    return true;
}

// One that wants to go down the pipe.
bool BellowsPipe::findPlayer()
{
    for (CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL;
         manager = manager->next[Collider::SIDE_TOP]) {
        StageActor* actor = manager->owner;
        if (actor == NULL || actor->actorType != ACTOR_PLAYER)
            continue;
        s8 id = manager->playerID;
        if ((u32)id >= Game::PLAYER_MAX)
            continue;
        fx32 x = actor->position.x;
        Vec3 feet;
        actor->collisionMgr.getBottomSensorSize(feet);
        if (x + feet.x > position.x - PIPE_RADIUS && x + feet.y < position.x + PIPE_RADIUS
            && static_cast<Player*>(actor)->getCannonTrigger()) {
            player = static_cast<Player*>(actor);
            playerID = id;
            return true;
        }
    }
    return false;
}

bool BellowsPipe::updateState()
{
    return (this->*updateFunction)(NULL);
}

bool BellowsPipe::switchState(StateFunction function, void* arg)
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

bool BellowsPipe::onPrepareResources()
{
    return pipe.setupTextures();
}

bool BellowsPipe::loadResources()
{
    Bellows::loadResources();
    Cork::loadResources();
    StageTileRenderer::loadPipeTextures();
    return true;
}

Object* BellowsPipe::construct()
{
    return new BellowsPipe;
}
