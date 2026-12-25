// ov010
#include "Actors/Goomba.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define LITTLE_STOMP_JUMP 1                 // instead of a velocity: the player hardly jumps
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-8)
#define HOP_VELOCITY FX32(2)                // to the music
#define WINGED_HOP_VELOCITY FX32(3)
#define SENSOR_UNK40000 0x40000

const u16 Goomba::stompedFrameIDs[2] = { 9, 9 };
const u16 Goomba::stompedFrameLengths[2] = { 6, 32 };
const u16 Goomba::turnWingsFrameIDs[3] = { 9, 10, 9 };
const u16 Goomba::turnFrameIDs[3] = { 10, 11, 10 };
const fx32 MiniGoomba::velocitiesX[2] = { FX32(0.25), FX32(-0.25) };
const fx32 Goomba::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const CollisionMgr::PointSensor Paragoomba::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(16));
const CollisionMgr::PointSensor Goomba::sideSensor(CollisionMgr::SENSOR_POINT, FX32(7), FX32(9));
const CollisionMgr::PointSensor MiniGoomba::bottomSensor(SENSOR_UNK40000, 0, 0);
const CollisionMgr::PointSensor Goomba::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor MiniGoomba::sideSensor(SENSOR_UNK40000, 0xED8, 0xED8);
const fx32 Goomba::pipeVelocitiesX[4] = { 0, 0, FX32(-0.5), FX32(0.5) };
const fx32 Goomba::pipeVelocitiesY[4] = { FX32(0.5), FX32(-0.5), 0, 0 };
const fx32 Goomba::pipeTargetsX[4] = { 0, 0, FX32(-16), FX32(16) };
const u16 Goomba::walkWingsFrameIDs[8] = { 12, 13, 14, 15, 16, 17, 18, 19 };
const fx32 Goomba::pipeTargetsY[4] = { FX32(16), FX32(-16), 0, 0 };
const AcConfig Goomba::acConfig = {
    { 0, FX32(8), FX32(7), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const ActorProfile Goomba::profile = { construct, 0x53, 0xA0, NULL };
const ActorProfile Paragoomba::profile = { construct, 0x54, 0xA1, NULL };
const ActorProfile MiniGoomba::profile = { construct, 0x55, 0xA2, NULL };

inline void Goomba::startAnimation(AnimationType type)
{
    animationType = type;
    animationFrameTimer = 0;
    animationFrameID = 0;
}

inline bool Goomba::advanceFrame(u32 duration)
{
    animationFrameTimer++;
    if (animationFrameTimer < duration)
        return false;
    animationFrameTimer = 0;
    animationFrameID++;
    return true;
}

Goomba::~Goomba()
{
}

s32 Goomba::onDestroy()
{
    return true;
}

void Goomba::onCleanupResources()
{
}

#ifdef NSMB_PC
// With the program's model instead of the picture, if it has one.
bool Goomba::drawModel()
{
    u32 model = wingedFlag == true ? PC_MODEL_PARAGOOMBA : PC_MODEL_GOOMBA;
    if (!PC_hasModel(model) || spriteFrameID == PICTURE_STUNNED)
        return false;
    bool inPipe = isInState(&Goomba::pipeExitState) && !permanentDestroy;
    Vec3s angle(rotation);
    PCPicture picture;
    picture.place = position;
    wrapPosition(picture.place, &angle, true);
    picture.place.z = layerPosition[backLayer || inPipe];
    picture.angle = angle.x;
    picture.pivotY = FX32(8);
    picture.scale.x = picture.scale.y = picture.scale.z = miniGoombaFlag ? FX32(0.53125) : FX32(1);
    picture.turn = directionalRotationY[direction];
    picture.tilt = 0;

    u32 motion = PC_MOTION_WALK;
    fx32 time = 0;
    switch (animationType) {
    case ANIMATION_STOMPED:
        motion = PC_MOTION_FLAT;
        time = (30 - PC_clamp(stompCooldown, 0, 30)) * FX32(1) / 30;
        break;
    case ANIMATION_TURN:
    case ANIMATION_WINGS_TURN: {
        s32 frames = animationType == ANIMATION_TURN ? 2 : 4;
        u8 from = animationFrameID >= 2 ? direction ^ 1 : direction;        // it changes on the way
        picture.turn = PC_turnBetween(directionalRotationY[from], directionalRotationY[from ^ 1],
                                      animationFrameID * frames + animationFrameTimer, frames * 3);
        break;
    }
    default: {
        s32 frames = animationType == ANIMATION_WINGS_JUMP ? 2 : 4;
        time = (animationFrameID * frames + animationFrameTimer) * FX32(1) / (frames * 8);
        break;
    }
    }
    PC_drawInstead(picture, model, motion, time);
    return true;
}
#endif

s32 Goomba::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);

    u32 flip = direction != RIGHT ? OAM::FLIP_X : 0;
    u32 priority;
    if (isInState(&Goomba::pipeExitState) && !permanentDestroy)
        priority = OAM::PRIORITY_2;
    else
        priority = getSpriteFlags(0);
    OAM::Flags flags = (OAM::Flags)(flip | priority);
    Vec2 scale(FX32(1), FX32(1));
    if (miniGoombaFlag) {
        scale.x = FX32(0.53125);
        scale.y = FX32(0.53125);
    }
    s16 pivot[2] = { 0, -8 };
    s32 firstPicture = wingedFlag == true ? WINGED_PICTURES : 0;
    if (invisibleFlag)
        return true;
#ifdef NSMB_PC
    if (drawModel())
        return true;
#endif
    OAM::drawSprite(pictures[spriteFrameID + firstPicture], place.x, place.y, flags, 0, 3, &scale, angle.x, pivot,
                    OAM::SETTINGS_NONE);
    if (Game::wrapType == Game::WRAP_STATIC) {
        bool atEdge = false;
        if (place.x < FX32(16)) {
            place.x += FX32(256);
            atEdge = true;
        } else if (place.x > FX32(240)) {
            place.x -= FX32(256);
            atEdge = true;
        }
        if (atEdge)
            OAM::drawSprite(pictures[spriteFrameID + firstPicture], place.x, place.y, flags, 0, 3, &scale, angle.x, pivot,
                            OAM::NO_WRAP);
    }
    return true;
}

bool Goomba::updateMain()
{
    if (unk43C != 0)
        unk43C--;
    updateState(NULL);
    if (Game::isVS()) {
        Vec3 center = Vec3::add(position, centerOffset);
        if (CollisionMgr::getSolidTileType(center.x, center.y) != TILE_EMPTY) {
            onFatalDamage();
            return true;
        }
    }
    destroyInactive(0);
    if (manualTimerA != 0)
        manualTimerA--;
    return true;
}

s32 Goomba::onCreate()
{
    u16 objectID = id;
    u32 settings = this->settings;
    activeCollider.init(this, acConfig, 0);
    miniGoombaFlag = false;
    musicTriggered = false;
    if (objectID == MINI_GOOMBA) {
        if (settings & SETTING_DOWN)
            position.y -= FX32(8);
        if (settings & SETTING_RIGHT)
            position.x += FX32(8);
        miniGoombaFlag = true;
        stompTriggerHeight = 1;
        hitboxRect.x = 0;
        hitboxRect.y = FX32(4);
        hitboxRect.halfWidth = FX32(5);
        hitboxRect.halfHeight = FX32(4);
        activeCollider.config.rect = hitboxRect;
        centerOffset.x = 0;
        centerOffset.y = FX32(4);
        centerOffset.z = 0;
    } else {
        centerOffset.x = 0;
        centerOffset.y = FX32(8);
        centerOffset.z = 0;
    }
    activeCollider.link();
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    animationFrameID = 0;
    spriteFrameID = 0;
    invisibleFlag = false;
    animationFrameTimer = 0;
    stunnedTrigger = false;
    stationaryFlag = false;
    wingedFlag = false;
    relativeDefeatSpin = true;
    musicTriggered = true;

    if (objectID == PARAGOOMBA) {
        collisionMgr.init(this, &bottomSensor, &Paragoomba::topSensor, &sideSensor, NULL);
        paraTurnTimer = 0;
        paraJumpCounter = 0;
        switchState(&Goomba::paraWalkState, NULL);
        wingedFlag = true;
        return true;
    }
    if (miniGoombaFlag)
        collisionMgr.init(this, &MiniGoomba::bottomSensor, NULL, &MiniGoomba::sideSensor, NULL);
    else
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    if (miniGoombaFlag) {
        switchState(&Goomba::walkState, NULL);
        return true;
    }
    u32 origin = settings & SETTING_ORIGIN;
    if (origin == ORIGIN_MEGA_DROP) {
        if (Game::getPlayerCount() == 1) {
            droppedBottomSensor.flags = CollisionMgr::SENSOR_DONT_MOVE;
            droppedBottomSensor.x = 0;
            droppedBottomSensor.y = 0;
            collisionMgr.init(this, &droppedBottomSensor, NULL, &sideSensor, NULL);
        }
        switchState(&Goomba::megaDroppedState, NULL);
    } else if (origin == ORIGIN_PIPE) {
        pipeDirection = settings >> SETTING_PIPE_SHIFT & 0xF;
        activeCollider.config.detectGroups &= ~AC_BIT(GROUP_ENTITY);
        switchState(&Goomba::pipeExitState, NULL);
    } else {
        switchState(&Goomba::walkState, NULL);
    }
    return true;
}

bool Goomba::pipeExitState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = pipeVelocitiesX[pipeDirection];
        velocity.y = pipeVelocitiesY[pipeDirection];
        velocity.z = 0;
        pipeTargetX = position.x + pipeTargetsX[pipeDirection];
        pipeTargetY = position.y + pipeTargetsY[pipeDirection];
        if (pipeDirection == PIPE_LEFT)
            direction = LEFT;
        else if (pipeDirection == PIPE_RIGHT)
            direction = RIGHT;
        else
            direction = getHorizontalDirectionToPlayer(position);
    } else if (updateStep != -1) {
        applyMovement();
        bool out = false;
        if (pipeDirection == PIPE_UP) {
            if (position.y >= pipeTargetY) {
                position.y = pipeTargetY;
                out = true;
            }
        } else if (pipeDirection == PIPE_DOWN) {
            if (position.y <= pipeTargetY) {
                position.y = pipeTargetY;
                out = true;
            }
        } else if (pipeDirection == PIPE_LEFT) {
            if (position.x <= pipeTargetX) {
                position.x = pipeTargetX;
                out = true;
            }
        } else {
            if (position.x >= pipeTargetX) {
                position.x = pipeTargetX;
                out = true;
            }
        }
        updateSpriteAnimation();
        if (out) {
            if (pipeDirection == PIPE_DOWN)
                switchState(&Goomba::pipeFallState, NULL);
            else
                switchState(&Goomba::walkState, NULL);
            activeCollider.config.detectGroups |= AC_BIT(GROUP_ENTITY);
        }
    }
    return true;
}

bool Goomba::paraTurnState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = -velocity.x;
        targetVelocity.x = FX32(1);
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        accelV = GRAVITY;
        startAnimation(ANIMATION_WINGS_TURN);
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateCollisionSensors();
        updateMusicEvents(WINGED_HOP_VELOCITY);
        updateLiquids(GRAVITY);
        if (animationType != ANIMATION_WINGS_TURN)
            switchState(&Goomba::paraWalkState, NULL);
        else if (updateSpriteAnimation())
            switchState(&Goomba::paraWalkState, NULL);
    }
    return true;
}

bool Goomba::paraWalkState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        startAnimation(ANIMATION_WINGS);
        spriteFrameID = 0;
        cooldownA = 0;
        accelV = FX32(-0.125);
        velocity.x = velocitiesX[direction];
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.y = FALL_SPEED;
    } else if (updateStep != -1) {
        applyMovement();
        updateVerticalVelocity();
        paraTurnTimer++;
        CollisionResponse touched = updateCollisionSensors();
        if (touched & TOUCHES_BOTTOM) {
            animationType = ANIMATION_WINGS;
            if (!quicksandFlag) {
                if (paraTurnTimer % 64 == 0 && direction != getHorizontalDirectionToPlayer(position))
                    switchState(&Goomba::paraTurnState, NULL);
                if (cooldownA == 0) {
                    paraJumpCounter++;
                    if (paraJumpCounter < 4) {
                        velocity.y = FX32(1);
                    } else {
                        cooldownA = 80;
                        paraJumpCounter = 0;
                        velocity.y = FX32(1);
                    }
                    animationType = ANIMATION_WINGS_JUMP;
                }
            }
        }
        if (touched & TOUCHES_TOP)
            velocity.y = FX32(-1);
        if (touched & TOUCHES_SIDES && isInState(&Goomba::paraWalkState))
            switchState(&Goomba::paraTurnState, NULL);
        updateMusicEvents(WINGED_HOP_VELOCITY);
        updateLiquids(GRAVITY);
        updateSpriteAnimation();
    }
    return true;
}

bool Goomba::pipeFallState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        accelV = GRAVITY;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (updateCollisionSensors() & TOUCHES_BOTTOM)
            switchState(&Goomba::walkState, NULL);
        updateLiquids(GRAVITY);
        updateSpriteAnimation();
    }
    return true;
}

bool Goomba::megaDroppedState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        accelV = GRAVITY;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        megaDropStep = DROP_ABOVE_SCREEN;
    } else if (updateStep != -1) {
        rotation.x += 0x800;
        updateVerticalVelocity();
        applyMovement();
        if (Game::getPlayerCount() == 1)
            updateMegaDropped();
        updateSpriteAnimation();
    }
    return true;
}

bool Goomba::stompedState(void* arg)
{
    if (updateStep == 0) {
        startAnimation(ANIMATION_STOMPED);
        spriteFrameID = stompedFrameIDs[0];
        updateStep++;
        rotation.y = 0;
        stompCooldown = 30;
        permanentDestroy = true;
        activeCollider.config.detectAttacks = 0;
    } else if (updateStep != -1) {
        if (stompCooldown != 0) {
            stompCooldown--;
        } else {
            activeCollider.unlink();
            destroy(true);
        }
        updateSpriteAnimation();
    }
    return true;
}

bool Goomba::turnState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        startAnimation(ANIMATION_TURN);
    } else if (updateStep != -1) {
        if (!stationaryFlag) {
            updateVerticalVelocity();
            applyMovement();
        }
        if (updateCollisionSensors() & TOUCHES_BOTTOM)
            stompTriggerHeight = 0;
        updateLiquids(GRAVITY);
        if (updateSpriteAnimation())
            switchState(&Goomba::walkState, NULL);
        updateMusicEvents(HOP_VELOCITY);
    }
    return true;
}

bool Goomba::walkState(void* arg)
{
    if (updateStep == 0) {
        updateStep++;
        startAnimation(ANIMATION_WALK);
        accelV = GRAVITY;
        velocity.x = miniGoombaFlag ? MiniGoomba::velocitiesX[direction] : velocitiesX[direction];
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
    } else if (updateStep != -1) {
        if (!stationaryFlag) {
            updateVerticalVelocity();
            applyMovement();
        }
        rotation.x = 0;
        CollisionResponse touched = updateCollisionSensors();
        if (touched & TOUCHES_BOTTOM)
            stompTriggerHeight = 0;
        if (touched & TOUCHES_SIDES)
            switchState(&Goomba::turnState, NULL);
        updateLiquids(GRAVITY);
        updateSpriteAnimation();
        updateMusicEvents(HOP_VELOCITY);
    }
    return true;
}

bool Goomba::updateDefeated()
{
    rotation.x += 0x800;
    updateVerticalVelocity();
    applyVelocity();
    updateLiquids(GRAVITY);
    updateSpriteAnimation();
    destroyInactive(0);
    return true;
}

bool Goomba::updateSpriteAnimation()
{
    if (stunnedTrigger) {
        if (stunnedCooldown != 0) {
            stunnedCooldown--;
        } else {
            stunnedTimer++;
            stunnedCooldown = 4;
            if (stunnedTimer >= 13) {
                stunnedTrigger = false;
                stationaryFlag = false;
                wingedFlag = false;
            }
        }
        if (wingedFlag) {
            spriteFrameID = PICTURE_STUNNED;
            return false;
        }
    }

    switch (animationType) {
    case ANIMATION_WALK:
        if (advanceFrame(4) && animationFrameID >= 8)
            animationFrameID = 0;
        spriteFrameID = animationFrameID;
        break;
    case ANIMATION_STOMPED:
        if (advanceFrame(stompedFrameLengths[animationFrameID]) && animationFrameID >= 3) {
            animationFrameID = 2;
            return true;
        }
        spriteFrameID = stompedFrameIDs[animationFrameID];
        break;
    case ANIMATION_TURN:
        if (advanceFrame(2)) {
            if (animationFrameID == 2)
                direction ^= 1;
            if (animationFrameID >= 3) {
                animationFrameID = 2;
                return true;
            }
        }
        spriteFrameID = turnFrameIDs[animationFrameID];
        break;
    case ANIMATION_WINGS:
        if (advanceFrame(4) && animationFrameID >= 8)
            animationFrameID = 0;
        spriteFrameID = walkWingsFrameIDs[animationFrameID];
        break;
    case ANIMATION_WINGS_JUMP:
        if (advanceFrame(2) && animationFrameID >= 8)
            animationFrameID = 0;
        spriteFrameID = animationFrameID;
        break;
    case ANIMATION_WINGS_TURN:
        if (advanceFrame(4)) {
            if (animationFrameID == 2)
                direction ^= 1;
            if (animationFrameID >= 3) {
                animationFrameID = 2;
                return true;
            }
        }
        spriteFrameID = turnWingsFrameIDs[animationFrameID];
        break;
    }
    return false;
}

void Goomba::updateMegaDropped()
{
    switch (megaDropStep) {
    case DROP_ABOVE_SCREEN: {
        Player& player = *Game::getPlayer(Game::localPlayerID);
        if (position.y - FX32(16) <= -Stage::cameraY[player.linkedPlayerID])
            megaDropStep = DROP_FIRST_LOOK;
        break;
    }
    case DROP_FIRST_LOOK: {
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        updateLiquidPhysics(position, GRAVITY);
        if (ground == CollisionMgr::NOTHING) {
            megaDropStep = DROP_LANDING;
            droppedBottomSensor.flags = CollisionMgr::SENSOR_POINT;
        } else {
            megaDropStep = DROP_THROUGH;
        }
        break;
    }
    case DROP_THROUGH: {
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        updateLiquidPhysics(position, GRAVITY);
        if (ground == CollisionMgr::NOTHING) {
            megaDropStep = DROP_LANDING;
            droppedBottomSensor.flags = CollisionMgr::SENSOR_POINT;
        }
        break;
    }
    default:
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            rotation.x = 0;
            switchState(&Goomba::walkState, NULL);
        }
        updateLiquidPhysics(position, GRAVITY);
        break;
    }
}

void Goomba::onMegaWalkShockwave()
{
    if (!isInState(&Goomba::megaDroppedState))
        velocity.y = HOP_VELOCITY;
}

void Goomba::onStomped()
{
    // It is flat now: hardly anything else hits it.
    properties |= SURVIVES_GOAL | NO_GROUND_POUND | NO_MEGA_KICK | NO_MEGA | NO_STARMAN | NO_SLIDING | NO_BLUE_SHELL
        | FENCE_SLAM;
    activeCollider.config.detectAttacks &= ~(AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_ENTITY));
    activeCollider.config.options |= AC_NO_BOUNCE;
}

void Goomba::damagePlayer(ActiveCollider& self, Player& player)
{
    if (isInState(&Goomba::stompedState))
        return;
    fx32 jumpVelocity = STOMP_JUMP_VELOCITY;
    if (miniGoombaFlag && liquidFlag && player.isMini())
        jumpVelocity = LITTLE_STOMP_JUMP;
    PlayerStompType stomp = updatePlayerStomp(self, jumpVelocity, true, false);
    if (stomp != STOMP_NONE) {
        if (wingedFlag == true) {
            if (stomp == STOMP_MINI)
                return;
            wingedFlag = false;
            switchState(&Goomba::walkState, NULL);
        } else if (miniGoombaFlag) {
            switchState(&Goomba::stompedState, NULL);
            if (stomp == STOMP_MINI) {
                setStompCollision(player);
                getScorePointsRegular(player.cycleStandardScoreCombo(), 0, FX32(24), player.linkedPlayerID);
            }
        } else {
            if (stomp == STOMP_MINI)
                return;
            switchState(&Goomba::stompedState, NULL);
            setStompCollision(player);
        }
        return;
    }

    u8 side = getDirectionOf(self.intersectionDistX[GROUP_PLAYER]);
    if (stopPlayerInShell(self, player) != NOT_IN_SHELL) {
        if (direction != side && !isInState(&Goomba::turnState))
            switchState(&Goomba::turnState, NULL);
        return;
    }
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    direction = isInFrontOfTarget(player);
    if (Game::getPlayerCount() == 1)
        manualTimerA = 2;
    if (wingedFlag == true) {
        if (isInState(&Goomba::paraTurnState))
            switchState(&Goomba::paraWalkState, NULL);
        velocity.x = velocitiesX[direction];
        return;
    }
    if (isInState(&Goomba::turnState)) {
        switchState(&Goomba::walkState, NULL);
        spriteFrameID = animationFrameID;
    }
    velocity.x = miniGoombaFlag ? MiniGoomba::velocitiesX[direction] : velocitiesX[direction];
}

void Goomba::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    if (!((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0)))
        return;
    if (wingedFlag == true) {
        if (!isInState(&Goomba::paraTurnState))
            switchState(&Goomba::paraTurnState, NULL);
        return;
    }
    if (isInState(&Goomba::turnState) || isInState(&Goomba::megaDroppedState) || isInState(&Goomba::stompedState))
        return;
    switchState(&Goomba::turnState, NULL);
}

bool Goomba::playerCollision(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType != ACTOR_PLAYER)
        return false;
    Player& player = *(Player*)other.owner;
    // Any player but the smallest kicks a little one out of the way as a mega player does.
    if (miniGoombaFlag && !player.isMini()) {
        if (other.config.group == GROUP_PLAYER_SPECIAL) {
            if (setMegaKickCollision(player))
                return true;
        } else if (setMegaCollision(player)) {
            return true;
        }
    }
    return StageEntity::playerCollision(self, other);
}

void Goomba::doPlayerJump(Player& player, fx32 velocity)
{
    fx32 force = velocity + player.constants->jumpVelocity;
    if (velocity == LITTLE_STOMP_JUMP)
        force = FX32(1);
    else if (player.isMini())
        force = FX_Mul(force, FX32(0.8125));
    else if (player.getHigherJump())
        force = FX_Mul(force, FX32(0.84375));
    if (player.actionFlag & Player::ACTION_SPINNING) {
        Vec3 place = player.position;
        place.z = FX32(512);
        Particle::Handler::createParticle(0xF5, place);
        Particle::Handler::createParticle(0xF6, place);
        Particle::Handler::createParticle(0xF7, place);
    }
    player.doJump(force, 0, false, true, player.scoreJumpVariation);
    stompGraceTimer = 4;
}

bool Goomba::updateMusicEvents(fx32 jumpVelocity)
{
    if (!musicTriggered || SND::bgmVariables[2] <= 0)
        return false;
    if (jumpVelocity == WINGED_HOP_VELOCITY) {
        velocity.y = jumpVelocity;
        return true;
    }
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        velocity.y = jumpVelocity;
        stompTriggerHeight = 3;
        return true;
    }
    return false;
}

void Goomba::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Goomba::walkState, NULL);
    (this->*updateFunction)(arg);
}

bool Goomba::switchState(StateFunction function, void* arg)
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

Object* MiniGoomba::construct()
{
    return new MiniGoomba;
}

Object* Paragoomba::construct()
{
    return new Paragoomba;
}

Object* Goomba::construct()
{
    return new Goomba;
}

Paragoomba::~Paragoomba()
{
}

MiniGoomba::~MiniGoomba()
{
}
