// ov118
#include "Actors/SoftGround.hpp"
#include "Game/Game.hpp"
#include "Math/Curve.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/Player.hpp"

#define TOP_COLOR GX_RGB(31, 31, 0)
#define BOTTOM_COLOR GX_RGB(16, 16, 0)

#define COLUMN_WIDTH FX32(16)
#define HOLE_DEPTH FX32(32)                 // deeper than where the player landed
#define WIDE_HOLE_COLUMNS 4
#define HOLE_COLUMNS 2

#define DIG_SPEED_MIN FX32(0.125)
#define DIG_SPEED_MAX FX32(2)
#define DIG_SHIFT 3                         // it digs this part of the way that is left
#define RISE_SPEED_MIN FX32(0.125)
#define RISE_SPEED_MAX FX32(2.5)
#define RISE_ACCELERATION FX32(0.3125)
#define RISE_SHIFT 4
#define WAIT_TIME 96

const ActorProfile SoftGround::profile = { construct, 0xC7, 0xF6, NULL };

// Points of the picture are in units of 64 pixels.
static inline fx16 toPoint(fx32 value) { return value >> 6; }

void SoftGroundPicture::render(const Vec3& position, const Vec2* points, const Vec2* pointsEnd, Vec2* curve)
{
    const Vec2* curveEnd = Curve::bendPoints(points, pointsEnd, curve, SoftGround::CURVE_POINTS,
                                             FX32(1) / SoftGround::CURVE_POINTS);
    G3_Translate(position.x, position.y, position.z);
    G3_Scale(FX32(64), FX32(64), FX32(64));
    G3_MaterialColorDiffAmb(0, 0, true);
    G3_MaterialColorSpecEmi(0, 0, false);
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_BACK, 0, 16, 0);
    G3_TexImageParam(0);
    G3_Begin(GX_BEGIN_QUAD_STRIP);
    const Vec2* point = curve;
    fx16 x = toPoint(point->x);
    G3_Color(TOP_COLOR);
    G3_Vtx(x, toPoint(point->y), 0);
    G3_Color(BOTTOM_COLOR);
    G3_VtxXY(x, bottom);
    point++;
    do {
        x = toPoint(point->x);
        G3_Color(TOP_COLOR);
        G3_VtxXY(x, toPoint(point->y));
        G3_Color(BOTTOM_COLOR);
        G3_VtxXY(x, bottom);
        point++;
    } while (point < curveEnd);
    G3_End();
}

void SoftGroundPicture::setBottom(fx32 bottom)
{
    this->bottom = toPoint(bottom);
}

s32 SoftGround::onDestroy()
{
    if (columnsEnd != NULL)
        unlinkColumns();
    return true;
}

s32 SoftGround::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    picture.render(position, points, pointsEnd, curve);
    return true;
}

bool SoftGround::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateHoles();
    riseColumns();
    applyHoles();
    updatePlayers();
    updateColumns();
    setPoints();
    return true;
}

s32 SoftGround::onCreate()
{
    columnsEnd = NULL;
    collisionType = COLLISION_UNK1;
    position.z = FX32(192);
    u32 width = (settings & SETTING_WIDTH) + 1;
    u32 height = ((settings & SETTING_HEIGHT) >> SETTING_HEIGHT_SHIFT) + 1;
    fx32 bottom = -(s32)height << 16;
    columnCount = width;
    columnsEnd = columns + width;
    lowest = bottom + FX32(8);
    picture.setBottom(bottom);
    initColumns(bottom);
    initHoles();
    initPoints();
    return true;
}

void SoftGround::setPoints()
{
    Vec2* point = points + 1;
    SoftGroundColumn* column = columns;
    do {
        point[0].y = column->originPoint.y;
        point[1].y = column->originPoint.y;
        point += 2;
        column++;
    } while (column < columnsEnd);
}

void SoftGround::applyHoles()
{
    for (SoftGroundHole* hole = holes; hole < holes + PLAYER_COUNT; hole++) {
        Vec2 place;
        if (!hole->getPlace(place))
            continue;
        s32 index = (place.x - (hole->isWide ? FX32(24) : FX32(8)) - FX32(0.5)) >> 16;
        s32 end = index + (hole->isWide ? WIDE_HOLE_COLUMNS : HOLE_COLUMNS);
        for (SoftGroundColumn* column = columns + index; index < end; column++, index++) {
            if ((u32)index >= columnCount)
                continue;
            Vec2 origin(column->originPoint);
            if (origin.y > place.y) {
                origin.y = place.y;
                column->setRect(origin, column->endPoint);
                column->riseSpeed = RISE_SPEED_MIN;
                column->waitTime = WAIT_TIME;
            }
        }
    }
}

void SoftGround::updateHoles()
{
    for (SoftGroundHole* hole = holes; hole < holes + PLAYER_COUNT; hole++)
        hole->update();
}

void SoftGround::initHoles()
{
    fx32 groundY = position.y;
    for (SoftGroundHole* hole = holes; hole < holes + PLAYER_COUNT; hole++)
        hole->init(groundY);
}

void SoftGround::initPoints()
{
    pointsEnd = points + columnCount * 2 + 2;
    fx32 x = 0;
    Vec2* point = points;
    do {
        point[0].x = x;
        point[0].y = 0;
        point[1].x = x;
        point[1].y = 0;
        point += 2;
        x += COLUMN_WIDTH;
    } while (point < pointsEnd);
}

// Those on it go down with it, and dig when they come from a ground pound.
void SoftGround::updatePlayers()
{
    SoftGroundColumn* column = columns;
    do {
        for (CollisionMgr* rider = column->managers[Collider::SIDE_TOP]; rider != NULL; rider = rider->next[0]) {
            StageActor* actor = rider->owner;
            if (actor == NULL || actor->actorType != ACTOR_PLAYER)
                continue;
            Player& player = static_cast<Player&>(*actor);
            player.position.y = column->originPoint.y + position.y;
            if (!(player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING))
                continue;
            u32 playerID = player.linkedPlayerID;
            if (playerID < PLAYER_COUNT) {
                Vec2 place(player.position.x - position.x, player.position.y - position.y);
                holes[playerID].start(place, playerID, lowest);
            }
        }
        column++;
    } while (column < columnsEnd);
}

void SoftGround::riseColumns()
{
    SoftGroundColumn* column = columns;
    do {
        Vec2 origin(column->originPoint);
        if (column->waitTime != 0) {
            origin.y += RISE_SPEED_MIN;
            column->waitTime--;
        } else {
            s32 speed = column->riseSpeed + RISE_ACCELERATION;
            if (speed > RISE_SPEED_MAX)
                speed = RISE_SPEED_MAX;
            column->riseSpeed = speed;
            // Slower near the top.
            fx32 step = (-origin.y >> RISE_SHIFT) + RISE_SPEED_MIN;
            if (step > RISE_SPEED_MAX)
                step = RISE_SPEED_MAX;
            if (step > speed)
                step = speed;
            origin.y += step;
        }
        if (origin.y > 0)
            origin.y = 0;
        column->setRect(origin, column->endPoint);
        column++;
    } while (column < columnsEnd);
}

void SoftGround::unlinkColumns()
{
    SoftGroundColumn* column = columns;
    do {
        column->unlink();
        column++;
    } while (column < columnsEnd);
}

void SoftGround::updateColumns()
{
    SoftGroundColumn* column = columns;
    do {
        column->updatePosition();
        column++;
    } while (column < columnsEnd);
}

void SoftGround::initColumns(fx32 bottom)
{
    fx32 x = 0;
    SoftGroundColumn* column = columns;
    do {
        column->initEx(this, x, 0, x + COLUMN_WIDTH, bottom, NULL, NULL, NULL, 0, 0, NULL);
        column->link();
        column->riseSpeed = RISE_SPEED_MIN;
        column->waitTime = 0;
        x += COLUMN_WIDTH;
        column++;
    } while (column < columnsEnd);
}

Object* SoftGround::construct()
{
    return new SoftGround;
}

bool SoftGroundHole::getPlace(Vec2& place) const
{
    if (updateFunction == &SoftGroundHole::idleState)
        return false;
    place.x = this->place.x;
    place.y = this->place.y;
    return true;
}

void SoftGroundHole::start(const Vec2& place, u32 playerID, fx32 lowest)
{
    if (updateFunction == &SoftGroundHole::digState)
        return;
    if (playerID >= SoftGround::PLAYER_COUNT)
        return;
    Player* player = Game::getPlayer(playerID);
    if (player == NULL)
        return;
    isWide = player->isMega();
    this->place.x = place.x;
    this->place.y = place.y;
    this->playerID = playerID;
    targetY = place.y - HOLE_DEPTH;
    if (targetY < lowest)
        targetY = lowest;
    updateFunction = &SoftGroundHole::digState;
}

void SoftGroundHole::init(fx32 groundY)
{
    updateFunction = &SoftGroundHole::idleState;
    place.x = 0;
    place.y = 0;
    targetY = 0;
    this->groundY = groundY;
    playerID = 0;
    isWide = false;
}

void SoftGroundHole::digState()
{
    fx32 way = targetY - place.y;
    if (way >= 0) {
        isWide = false;
        updateFunction = &SoftGroundHole::idleState;
        return;
    }
    fx32 step = (way >> DIG_SHIFT) - DIG_SPEED_MIN;
    if (step < -DIG_SPEED_MAX)
        step = -DIG_SPEED_MAX;
    place.y += step;
    if (place.y < targetY)
        place.y = targetY;
}

void SoftGroundHole::idleState()
{
}
