// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Player/PlayerSounds.hpp"

// Moves the player and finds out what it touches: most of collisionFlag and environmentFlag comes from here.

#define OBJECT_PUSHING_PLATFORM 0xAE            // in ov088: it takes the player along like a conveyor belt

#define EXTERNAL_VELOCITY_MAX FX32(2)
#define FALL_VELOCITY FX32(2)                   // kept on the ground too: it stays on slopes that go down
#define SHELL_FALL_VELOCITY FX32(2.5)
#define WALL_SLIDE_FRAMES 16                    // so long after it left a wall it can still jump off it
#define GROUND_REMOVED_FRAMES 4                 // and so long off the ground
#define STAIRS_SLIDE_FRAMES 9
#define PUSH_FRAMES 60

#define MEGA_BUBBLE_SCALE FX32(1.0 / 7)

void Player::updatePhysics()
{
    if (physicsFlag & PHYSICS_HELD)
        return;
    pendulum.update();
    collisionMgr.playerFlags &= ~CollisionMgr::SNAP_TO_CLIMB_TOP;
    updateGravityAcceleration();
    updateVerticalVelocityLimit();
    if (actionFlag & ACTION_UNUSED_RUN) {
        unusedRunUpdateMovement();
        unusedRunUpdateAcceleration();
        unusedRunUpdateVelocity();
        updateSurfaceRotation();
        applyVelocity();
    } else if (actionFlag & ACTION_CLIMBING) {
        updateVelocityClamped();
        applyVelocity();
        collisionMgr.playerFlags |= CollisionMgr::SNAP_TO_CLIMB_TOP;
    } else {
        updateHorizontalMovement();
        updateHorizontalAcceleration();
        updateSurfaceRotation();
        updateVelocity();
        if (constrainedMovement != CONSTRAINED_TORNADO)
            VEC_Add(&position, &externalForce, &position);
        if (!isMega() && !isHoldingActor() && subActionFlag & SUB_ACTION_AIRBORNE && pendulum.grab())
            grabPendulum();
    }
    attenuateAcceleration();
    tryUpdateCollision(true);
    if (collisionFlag & TOUCHES_GROUND_SOON) {
        wallSlideLeftTimer = 0;
        wallSlideRightTimer = 0;
    }
    updateLiquidParticles();
    if (!(subActionFlag & SUB_ACTION_SILENT_LANDING) && collisionFlag & TOUCHES_GROUND
        && !(lastCollisionFlag & TOUCHES_GROUND)) {
        if (isMega())
            playSFXUnique(SFX_STEP_MEGA, &position);
        else if (!(actionFlag & ACTION_IN_SHELL) && collisionFlag & TOUCHES_TIGHTROPE)
            playSFXUnique(SFX_WALK_ON_ROPE, &position);
    }
    tryUpdateLayerPosition();
}

// Nothing makes the player run up walls, but this could still let it.
void Player::tryUpdateCollision(bool canAttach)
{
    bool toLeft = velH < 0;
    bool attached;
    if (canAttach && subActionFlag & SUB_ACTION_UNUSED_WALL_RUN && mainState == &Player::idleState
        && MATH_ABS(velH) >= constants->walkMaxVelocity && !isHoldingActor()) {
        attached = true;
    } else {
        attached = false;
        if (rotationAngle != 0 && collisionMgr.attached && !Game::getPlayerDead(linkedPlayerID))
            switchMainState(&Player::rotatedState, NULL);
    }
    collisionMgr.restoreSurfaceDirection(attached, toLeft);
    updateCollision(true);
}

void Player::updateCollision(bool damagePlayer)
{
    s8 player = linkedPlayerID;
    fx32 centerY = position.y + centerOffset.y;
    lastCollisionFlag = collisionFlag;
    lastEnvironmentFlag = environmentFlag;
    lastBottomTileType = bottomTileType;
    collisionFlag = 0;
    environmentFlag = 0;
    externalForce.x = 0;
    externalForce.y = 0;
    externalForce.z = 0;
    externalForceH = 0;
    adjustPosition();

    if (hitsTiles == true) {
        CollisionMgr::Result result = collisionMgr.updatePlayer(*this);
        u32 ground = collisionMgr.getBottomModifierType();
        u32 rightWall = collisionMgr.getSideModifierType(RIGHT);
        u32 leftWall = collisionMgr.getSideModifierType(LEFT);
        const Vec3& force = collisionMgr.appliedForce;
        bottomTileType = collisionMgr.bottomTileType;
        if (result & CollisionMgr::CEILING_ANY) {
            collisionFlag |= TOUCHES_CEILING;
            if (result & CollisionMgr::CEILING_DESTROYED)
                environmentFlag |= ENVIRONMENT_DESTROYED_CEILING;
        }

        updateLiquidCollision();
        if (collisionFlag & TOUCHES_WATER) {
            Vec3 mouth = MTX::getPosition(model.nodeTransforms.face);
            if (isMega()) {
                Vec3 offset(FX32(23), FX32(-1), 0);
                MtxFx43 rotation = model.nodeTransforms.face;
                rotation.m[3][2] = 0;
                rotation.m[3][1] = 0;
                rotation.m[3][0] = 0;
                MTX_MultVec43(&offset, &rotation, &offset);
                offset *= MEGA_BUBBLE_SCALE;
                VEC_Add(&mouth, &offset, &mouth);
                megaBubblesEmitter = Particle::Handler::runEmitterManualLiquid(megaBubblesEmitter, 0x85, mouth.x, mouth.y,
                                                                               mouth.z, NULL);
            } else {
                mouth.z += FX32(64);
                Particle::Handler::createBubbles(mouth.x, mouth.y, mouth.z);
            }
        }

        // What hurts.
        damageTileFlags = collisionMgr.damageFlags;
        damageTileType = collisionMgr.damageTileType;
        if (collisionFlag & TOUCHES_LIQUID) {
            switch (Stage::liquidType[player]) {
            case LIQUID_LAVA:
                damageTileFlags = DAMAGE_BOTTOM;
                damageTileType = DAMAGE_TILE_LAVA;
                break;

            case LIQUID_POISON:
                damageTileFlags = DAMAGE_BOTTOM;
                damageTileType = DAMAGE_TILE_POISON;
                break;
            }
        }

        if (result & CollisionMgr::ON_POLE)
            collisionFlag |= TOUCHES_POLE;
        if (result & CollisionMgr::CEILING_ANY) {
            physicsFlag |= PHYSICS_HIT_CEILING;
            if (collisionMgr.getTopModifierType() == TILE_ROPE) {
                collisionFlag |= TOUCHES_ROPE;
            } else if (velocity.y > 0 && mainState != &Player::climbState && mainState != &Player::pendulumState
                       && !(lastCollisionFlag & TOUCHES_CEILING)) {
                playSFXUnique(SFX_HIT_BLOCK, &position);
            }
            if (result & CollisionMgr::BLOCK_HIT)
                environmentFlag = ENVIRONMENT_ACTIVATED_CEILING;    // BUG: the other flags are gone
        }

        // The ground, also while it is on its way up from it.
        switch (ground) {
        case TILE_QUICKSAND:
            collisionFlag |= TOUCHES_QUICKSAND_TOP;
            break;

        case TILE_STAIRS:
            collisionFlag |= TOUCHES_COLLAPSED_STAIRS;
            slideTimer = STAIRS_SLIDE_FRAMES;
            break;

        case TILE_SMOOTH:
            collisionFlag |= TOUCHES_SMOOTH_GROUND;
            break;

        case TILE_SLOW:
            environmentFlag |= ENVIRONMENT_SLOW_GROUND;
            break;
        }
        if (CollisionMgr::compareTileModifier(position.x, centerY, TILE_QUICKSAND))
            collisionFlag |= TOUCHES_QUICKSAND;
        if (result & CollisionMgr::SLOPE_BLOCKED)
            collisionFlag |= TOUCHES_BLOCKED_SLOPE;
        if (result & CollisionMgr::BRICK_HIT_SMALL)
            collisionFlag |= TOUCHES_ONE_UP_BRICK;
        if (velocity.y < 0 && (actionFlag & ACTION_CLIPPED || physicsFlag & PHYSICS_LAKITU_CLOUD))
            collisionFlag |= TOUCHES_COLLIDER_GROUND | TOUCHES_GROUND;

        if (result & CollisionMgr::GROUND_ANY) {
            collisionFlag |= TOUCHES_GROUND_SOON;
            groundAngle = collisionMgr.getGroundAngleAbs(direction);
            groundSteepness = collisionMgr.getGroundSteepness();
            if (result & CollisionMgr::BRICK_HIT)
                environmentFlag |= ENVIRONMENT_DESTROYED_GROUND;
            if (transitionFlag & TRANSITION_IN_SNOW)
                environmentFlag |= ENVIRONMENT_SNOW;

            if (velocity.y <= 0) {
                collisionFlag |= TOUCHES_GROUND;
                switch (ground) {
                case TILE_ICE:
                    collisionFlag |= TOUCHES_SLIPPERY_GROUND;
                    break;

                case TILE_SNOW:
                    environmentFlag |= ENVIRONMENT_SNOW;
                    break;

                case TILE_LEDGE:
                    collisionFlag |= TOUCHES_LEDGE;
                    break;

                case TILE_SAND:
                    environmentFlag |= ENVIRONMENT_SAND;
                    break;

                case TILE_SURFACE:
                    environmentFlag |= ENVIRONMENT_UNK80;
                    break;
                }
                if (result & (CollisionMgr::GROUND_COLLIDER_FLAT | CollisionMgr::GROUND_PLATFORM
                              | CollisionMgr::GROUND_COLLIDER))
                    collisionFlag |= TOUCHES_COLLIDER_GROUND;
                if (result & CollisionMgr::GROUND_DEFORMING)
                    collisionFlag |= TOUCHES_TIGHTROPE;
                if (position.y > lastPosition.y && !(result & CollisionMgr::GROUND_SLOPE))
                    collisionFlag |= TOUCHES_EDGE;
            }

            if (ground == TILE_CONVEYOR_RIGHT || ground == TILE_CONVEYOR_LEFT) {
                if (ground == TILE_CONVEYOR_LEFT)
                    environmentFlag |= ENVIRONMENT_CONVEYOR_LEFT;
                else
                    environmentFlag |= ENVIRONMENT_CONVEYOR_RIGHT;
                externalForce = force;
                externalForceH = force.x;
            }
            if (platformMgr.getPlatform() != NULL) {
                const StageActor* owner = platformMgr.getPlatform()->owner;
                if (owner != NULL && owner->id == OBJECT_PUSHING_PLATFORM)
                    externalForceH = platformMgr.getPlatform()->owner->lastStep.x;
            }
            if (!(lastCollisionFlag & (TOUCHES_COLLIDER_GROUND | TOUCHES_GROUND))
                && !(lastEnvironmentFlag & (ENVIRONMENT_CONVEYOR_LEFT | ENVIRONMENT_CONVEYOR_RIGHT))) {
                if (collisionFlag & TOUCHES_COLLIDER_GROUND)
                    applyHorizontalExternalForce();
                else if (environmentFlag & (ENVIRONMENT_CONVEYOR_LEFT | ENVIRONMENT_CONVEYOR_RIGHT)
                         && !(actionFlag & ACTION_IN_SHELL))
                    applyHorizontalExternalForce();
            }
            if (externalForceH > EXTERNAL_VELOCITY_MAX)
                externalForceH = EXTERNAL_VELOCITY_MAX;
            else if (externalForceH < -EXTERNAL_VELOCITY_MAX)
                externalForceH = -EXTERNAL_VELOCITY_MAX;
        } else {
            if (CollisionMgr::raycastSolidTiles(position.x, position.y, FX32(16), CollisionMgr::RAY_DOWN))
                collisionFlag |= TOUCHES_GROUND_SOON;
        }

        if (collisionFlag & TOUCHES_GROUND) {
            if (collisionFlag & TOUCHES_WATER) {
                if (!(Game::flags & Game::FLAG_FLOATING))
                    setVerticalVelocity(-FALL_VELOCITY);
            } else if (collisionFlag & TOUCHES_ROPE) {
                setVerticalVelocity(0);
            } else if (ground == TILE_QUICKSAND) {
                if (physicsFlag & PHYSICS_LAKITU_CLOUD) {
                    setVerticalVelocity(0);
                    externalForce.x = 0;
                    externalForce.y = 0;
                    externalForce.z = 0;
                } else {
                    if (!(lastCollisionFlag & (TOUCHES_QUICKSAND_TOP | TOUCHES_QUICKSAND)) && velocity.y < 0)
                        spawnQuicksandParticles();
                    setVerticalVelocity(0);
                    externalForce = force;
                }
            } else if (collisionMgr.getGroundSlopeCollision() != CollisionMgr::NOTHING
                       || subActionFlag & SUB_ACTION_SLIDING || physicsFlag & PHYSICS_LAKITU_CLOUD) {
                setVerticalVelocity(0);
            } else if (actionFlag & ACTION_IN_SHELL) {
                setVerticalVelocity(-SHELL_FALL_VELOCITY);
            } else {
                setVerticalVelocity(-FALL_VELOCITY);
            }
        }

        // Walls.
        if (result & CollisionMgr::BLOCK_DESTROYED)
            collisionFlag |= TOUCHES_BROKEN_BLOCK;
        if (result & CollisionMgr::PIPE_DESTROYED)
            collisionFlag |= TOUCHES_BROKEN_PIPE;
        if (result & CollisionMgr::WALL_LEFT || actionFlag & ACTION_PUSHED_RIGHT)
            collisionFlag |= TOUCHES_WALL_LEFT;
        if (result & CollisionMgr::WALL_RIGHT || actionFlag & ACTION_PUSHED_LEFT)
            collisionFlag |= TOUCHES_WALL_RIGHT;
        if (actionFlag & ACTION_PUSHED_RIGHT || actionFlag & ACTION_PUSHED_LEFT)
            pushTimer = PUSH_FRAMES;
        if (collisionFlag & (TOUCHES_WALL_LEFT | TOUCHES_WALL_RIGHT)) {
            if (velocity.x < 0) {
                if (collisionFlag & TOUCHES_WALL_LEFT)
                    collisionFlag |= TOUCHES_PUSH_WALL;
            } else if (velocity.x > 0) {
                if (collisionFlag & TOUCHES_WALL_RIGHT)
                    collisionFlag |= TOUCHES_PUSH_WALL;
            } else if (result & wallClipCollisionMasks[direction]) {
                collisionFlag |= TOUCHES_PUSH_WALL;
            }
        }
        if (rightWall == TILE_STAIRS)
            collisionFlag |= TOUCHES_SMOOTH_WALL_RIGHT;
        if (leftWall == TILE_STAIRS)
            collisionFlag |= TOUCHES_SMOOTH_WALL_LEFT;

        if (collisionFlag & TOUCHES_CEILING && velocity.y > 0) {
            setVerticalVelocity(0);
            jumpDuration = 0;
        }
        if (!(actionFlag & ACTION_IN_SHELL) && !(actionFlag & (ACTION_PUSHED_RIGHT | ACTION_PUSHED_LEFT))) {
            if (velH < 0 && collisionFlag & TOUCHES_WALL_LEFT) {
                velH = 0;
                targetVelH = 0;
            } else if (velH > 0 && collisionFlag & TOUCHES_WALL_RIGHT) {
                velH = 0;
                targetVelH = 0;
            }
        }

        // Whether it can slide down a wall, and for how long it can jump off it.
        if (damageTileFlags != DAMAGE_NONE) {
            wallSlideLeftTimer = 0;
            wallSlideRightTimer = 0;
        } else {
            u32 fullWalls = collisionMgr.collisionResult & (CollisionMgr::WALL_FULL_RIGHT | CollisionMgr::WALL_FULL_LEFT);
            if (collisionFlag & TOUCHES_SMOOTH_WALL_LEFT) {
                wallSlideLeftTimer = 0;
            } else if (fullWalls & CollisionMgr::WALL_FULL_LEFT) {
                collisionFlag |= TOUCHES_FULL_WALL_LEFT;
                if (getLeftKeyHeld() && velocity.y < 0)
                    wallSlideLeftTimer = WALL_SLIDE_FRAMES;
            } else if (collisionFlag & TOUCHES_CEILING) {
                wallSlideLeftTimer = 0;
            }
            if (collisionFlag & TOUCHES_SMOOTH_WALL_RIGHT) {
                wallSlideRightTimer = 0;
            } else if (fullWalls & CollisionMgr::WALL_FULL_RIGHT) {
                collisionFlag |= TOUCHES_FULL_WALL_RIGHT;
                if (getRightKeyHeld() && velocity.y < 0)
                    wallSlideRightTimer = WALL_SLIDE_FRAMES;
            } else if (collisionFlag & TOUCHES_CEILING) {
                wallSlideLeftTimer = 0;                     // BUG: should be the right one
            }
        }

        // Fences and vines.
        if (collisionMgr.collisionResult & CollisionMgr::CLIMB_TOP_LEFT)
            collisionFlag |= TOUCHES_CLIMBABLE_TOP_LEFT;
        if (collisionMgr.collisionResult & CollisionMgr::CLIMB_TOP_RIGHT)
            collisionFlag |= TOUCHES_CLIMBABLE_TOP_RIGHT;
        if (collisionMgr.collisionResult & CollisionMgr::CLIMB_BOTTOM_LEFT)
            collisionFlag |= TOUCHES_CLIMBABLE_BOTTOM_LEFT;
        if (collisionMgr.collisionResult & CollisionMgr::CLIMB_BOTTOM_RIGHT)
            collisionFlag |= TOUCHES_CLIMBABLE_BOTTOM_RIGHT;
        // BUG: these two take the other flags away, and each other.
        if (CollisionMgr::getFilteredTileType(position.x, position.y + sensors.climb.top, TILE_CLIMBABLE))
            environmentFlag = ENVIRONMENT_CLIMBABLE_TOP;
        if (CollisionMgr::getFilteredTileType(position.x, position.y + sensors.climb.bottom, TILE_CLIMBABLE))
            environmentFlag = ENVIRONMENT_CLIMBABLE_BOTTOM;
    }

    Vec3 below;
    if (CollisionMgr::raycastSolidTileDown(position, below))
        collisionFlag |= TOUCHES_TILE_BELOW;

    // Between a wall and the edge of a picture that scrolls on its own.
    if (StageLayout::autoScrollNodes[player] != 0) {
        fx32 scrollSpeed = Stage::stageLayout->getAutoScrollSpeedX(player);
        if (scrollSpeed < 0) {
            if (collisionFlag & TOUCHES_WALL_LEFT && position.x > Stage::playerLimitRight[player]) {
                damageTileFlags = DAMAGE_BOTTOM;
                damageTileType = DAMAGE_TILE_CRUSHED;
            }
        } else if (scrollSpeed > 0) {
            if (collisionFlag & TOUCHES_WALL_RIGHT && position.x < Stage::playerLimitLeft[player]) {
                damageTileFlags = DAMAGE_BOTTOM;
                damageTileType = DAMAGE_TILE_CRUSHED;
            }
        }
    }
    if (damagePlayer)
        checkPitDeath();

    if (collisionFlag & TOUCHES_GROUND || actionFlag & ACTION_CLIMBING || mainState == &Player::monkeyBarsState) {
        scoreComboStandard = 0;
        scoreJumpVariation = 0;
        actionFlag &= ~ACTION_BOUNCY_BRICKS_JUMP;
        physicsFlag &= ~PHYSICS_WATER_TALL_JUMP;
        subActionFlag &= ~(SUB_ACTION_MEGA_JUMP | SUB_ACTION_NO_GROUND_POUND);
    } else {
        actionFlag |= ACTION_NO_GROUND;
    }

    if (collisionFlag & TOUCHES_GROUND) {
        Stage::playerGrounded[player] = true;
        if (groundSteepness == CollisionMgr::STEEPNESS_FLAT && !(collisionFlag & (TOUCHES_WALL_LEFT | TOUCHES_WALL_RIGHT))
            && mainState != &Player::crouchState) {
            groundRemovedTimer = GROUND_REMOVED_FRAMES;
        } else {
            groundRemovedTimer = 0;
        }
    } else {
        if (collisionFlag & (TOUCHES_WALL_LEFT | TOUCHES_WALL_RIGHT) || velocity.y > 0)
            groundRemovedTimer = 0;
        if (Math::tick(groundRemovedTimer) && velocity.y < 0)
            velocity.y = 0;
    }

    positionStep.x = position.x - lastPosition.x;
    positionStep.y = position.y - lastPosition.y;
    positionStep.z = position.z - lastPosition.z;
    if (damagePlayer) {
        if (sidesPushed & PUSHED_UP && crushCeiling())
            return;
        if (sidesPushed & PUSHED_DOWN && crushGround())
            return;
        if (sidesPushed & PUSHED_LEFT && crushLeftWall())
            return;
        if (sidesPushed & PUSHED_RIGHT)
            crushRightWall();
    }
}

// It has just come down on something that moves it: it goes on as fast as before, seen from outside.
void Player::applyHorizontalExternalForce()
{
    if (externalForceH < 0) {
        if (velH < 0) {
            velH -= externalForceH;
            if (velH > 0)
                velH = 0;
        }
    } else if (externalForceH > 0) {
        if (velH > 0) {
            velH -= externalForceH;
            if (velH < 0)
                velH = 0;
        }
    }
}

void Player::updateLiquidCollision()
{
    if (!isMini())
        physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
    if (CollisionMgr::getLiquidCollision(position.x, position.y, &liquidY, -1) != LIQUID_NONE) {
        collisionFlag |= TOUCHES_LIQUID;
        if (collisionFlag & TOUCHES_CEILING)
            physicsFlag &= ~PHYSICS_WALKING_ON_WATER;
        if (physicsFlag & PHYSICS_WALKING_ON_WATER && velocity.y < 0) {
            position.y = liquidY;
            collisionFlag |= TOUCHES_GROUND;
        }
    }

    fx32 top = position.y + sensors.top.y;
    if (position.y + centerOffset.y <= liquidY) {
        collisionFlag |= TOUCHES_WATER;
        if (!(lastCollisionFlag & TOUCHES_WATER) && velocity.y < FX32(-3))
            setVerticalVelocity(FX32(-1));
    }
    if (top <= liquidY)
        environmentFlag |= ENVIRONMENT_SENSOR_SUBMERGED;
    if (position.y + constants->bodyHeight <= liquidY)
        environmentFlag |= ENVIRONMENT_SUBMERGED;
}
