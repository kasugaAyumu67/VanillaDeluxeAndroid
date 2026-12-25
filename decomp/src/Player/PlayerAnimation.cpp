// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Player/PlayerAnimations.hpp"
#include "Player/PlayerResources.hpp"
#include "System/Cache.hpp"

using namespace PlayerResources;

// The animations of the body, and what the head and the cap do with them.

// In FILE_PL2, with the blue shell on the back.
enum {
    SHELL_RUN = 32,
    SHELL_WALK = 33,
    SHELL_DASH_2 = 34,
    SHELL_DASH = 35,
    SHELL_PUT_ON_CAP = 36
};

const Player::CharacterAnimation Player::idleAnimations[2] = { { 1, FILE_PL_MARIO }, { 1, FILE_PL_LUIGI } };
const Player::CharacterAnimation Player::walkAnimations[2] = { { 2, FILE_PL_MARIO }, { 2, FILE_PL_LUIGI } };
const Player::CharacterAnimation Player::runAnimations[2] = { { 0, FILE_PL_MARIO }, { 0, FILE_PL_LUIGI } };
const Player::CharacterAnimation Player::smallLandAnimations[2] = { { 36, FILE_PL }, { 36, FILE_PL } };

// While it carries something, and when it throws it.
const Player::CarryAnimation Player::carryAnimations[2] = {
    { FILE_PL, 22, FrameCtrl::ONCE },
    { FILE_PL, 23, FrameCtrl::ONCE }
};

const ActorProfile Player::profile = { Player::construct, 0x15, 0x1C, Game::loadPlayerResources };

Player::AnimationSet Player::animationSets[ANIM_COUNT] = {
    { FILE_PL_MARIO, 1, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },       // ANIM_WAIT
    { FILE_PL_MARIO, 2, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },        // ANIM_WALK
    { FILE_PL_MARIO, 0, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },        // ANIM_RUN
    { FILE_PL, 3, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },              // ANIM_DASH
    { FILE_PL, 4, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },              // ANIM_DASH_2
    { FILE_PL, 9, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_JUMP
    { FILE_PL, 10, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_JUMP_2
    { FILE_PL, 11, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_JUMP_END
    { FILE_PL, 0, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_DOUBLE_JUMP_1
    { FILE_PL, 1, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_DOUBLE_JUMP_2
    { FILE_PL, 2, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_DOUBLE_JUMP_END
    { FILE_PL, 12, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_ROLL_JUMP
    { FILE_PL, 15, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_TURN
    { FILE_PL, 16, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_TURN_END
    { FILE_PL, 8, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_GROUND_POUND_START
    { FILE_PL, 6, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_GROUND_POUND
    { FILE_PL, 7, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },                // ANIM_GROUND_POUND_END
    { FILE_PL, 14, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_STOOP
    { FILE_PL, 5, FrameCtrl::ONCE, 0, HEAD_ANIM_WAIT },                 // ANIM_FIRE
    { FILE_PL, 17, FrameCtrl::ONCE, 10, HEAD_ANIM_DOWN },               // ANIM_DOWN
    { FILE_PLNOVS, 0, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },         // ANIM_SLIP
    { FILE_PL, 18, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_SLIP_END
    { FILE_PLNOVS, 1, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_SLIP_LAND
    { FILE_PLNOVS, 2, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_SLIDE_KICK
    { FILE_PLNOVS, 3, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_SLIP_BACK
    { FILE_PLNOVS, 4, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_LOST
    { FILE_PL, 24, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_ROLL
    { FILE_PL, 24, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_ROLL_LOOP
    { FILE_PL, 19, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_CARRY_START
    { FILE_PL, 20, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_CARRY_WAIT
    { FILE_PL, 21, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_CARRY_WALK
    { FILE_PL, 23, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_CARRY_THROW
    { FILE_PL, 13, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_SCALE_UP
    { FILE_PL, 25, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_WALL_JUMP
    { FILE_PL, 26, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_WALL_SLIDE
    { FILE_PLNOVS, 57, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_SWIM_IN
    { FILE_PLNOVS, 58, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SWIM_WAIT
    { FILE_PLNOVS, 59, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_PADDLE_1
    { FILE_PLNOVS, 60, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SWIM
    { FILE_PLNOVS, 61, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_PADDLE_2
    { FILE_PLNOVS, 62, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_PADDLE_END
    { FILE_PLNOVS, 5, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_TREE_START
    { FILE_PLNOVS, 6, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },         // ANIM_TREE_WAIT
    { FILE_PLNOVS, 7, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },         // ANIM_TREE_CLIMB
    { FILE_PLNOVS, 8, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },         // ANIM_TREE_POSE
    { FILE_PL, 27, FrameCtrl::ONCE, 10, HEAD_ANIM_DOWN },               // ANIM_SHFDN
    { FILE_PL, 28, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_PUSH
    { FILE_PL, 29, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_SPIN_JUMP
    { FILE_PL, 30, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_SPIN_JUMP_END
    { FILE_PLNOVS, 9, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },            // ANIM_MONKEY_START
    { FILE_PLNOVS, 10, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_MONKEY_WAIT_RIGHT
    { FILE_PLNOVS, 11, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_MONKEY_WAIT_LEFT
    { FILE_PLNOVS, 12, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_MONKEY_RIGHT_TO_LEFT
    { FILE_PLNOVS, 13, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_MONKEY_LEFT_TO_RIGHT
    { FILE_PLNOVS, 14, FrameCtrl::LOOPING, 10, HEAD_ANIM_FIRE_JUMP },   // ANIM_BURNING_JUMP
    { FILE_PL, 31, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_CROUCH
    { FILE_PLNOVS, 63, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SWIM_CARRY
    { FILE_PLNOVS, 65, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_PADDLE_CARRY
    { FILE_PLNOVS, 64, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_SWIM_THROW
    { FILE_PL, 32, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_DOWN_BACKWARD
    { FILE_PL, 33, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_DOWN_FORWARD
    { FILE_PL, 34, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_SHOOT
    { FILE_PLNOVS, 15, FrameCtrl::LOOPING, 10, HEAD_ANIM_FIRE_JUMP },   // ANIM_ELECTRIC_SHOCK
    { FILE_PLNOVS, 16, FrameCtrl::ONCE, 10, HEAD_ANIM_FIRE_JUMP },      // ANIM_ELECTRIC_DOWN
    { FILE_PLNOVS, 17, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_ROPE_WALK
    { FILE_PL2, 0, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_MEGA_WALK
    { FILE_PL2, 5, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_MEGA_JUMP_START
    { FILE_PL2, 4, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_MEGA_JUMP_END
    { FILE_PL2, 3, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_MEGA_GROUND_POUND_START
    { FILE_PL2, 1, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_MEGA_GROUND_POUND
    { FILE_PL2, 2, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_MEGA_GROUND_POUND_END
    { FILE_PLNOVS, 18, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_WALL_WAIT
    { FILE_PLNOVS, 19, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_WALL_WALK_LEFT
    { FILE_PLNOVS, 20, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_WALL_WALK_RIGHT
    { FILE_PLNOVS, 21, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_HANG_START
    { FILE_PLNOVS, 22, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_HANG_UP
    { FILE_PLNOVS, 23, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_HANG_WAIT
    { FILE_PLNOVS, 24, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_HANG_WALK_LEFT
    { FILE_PLNOVS, 25, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_HANG_WALK_RIGHT
    { FILE_PLNOVS, 26, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_ROPE_SWING
    { FILE_PL2, 6, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },            // ANIM_SPIN_JUMP_2
    { FILE_PL2, 7, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_JUMP_B
    { FILE_PL2, 8, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_JUMP_C
    { FILE_PL2, 9, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },               // ANIM_JUMP_D
    { FILE_PL2, 11, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_B_1
    { FILE_PL2, 12, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_B_2
    { FILE_PL2, 13, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_C_1
    { FILE_PL2, 14, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_C_2
    { FILE_PL2, 15, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_D_1
    { FILE_PL2, 16, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_D_2
    { FILE_PL2, 17, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_E_1
    { FILE_PL2, 18, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DOUBLE_JUMP_E_2
    { FILE_PL2, 10, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_JUMP_E
    { FILE_PL2, 19, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },           // ANIM_LOW_WALK
    { FILE_PL2, 20, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_DEAD
    { FILE_PL2, 21, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },           // ANIM_DEAD_POSE
    { FILE_PLNOVS, 27, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_GOAL_JUMP
    { FILE_PLNOVS, 28, FrameCtrl::ONCE, 10, HEAD_ANIM_GOAL_PUT_ON_CAP },// ANIM_GOAL_PUT_ON_CAP
    { FILE_PL2, 22, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },            // ANIM_DOOR_WALK
    { FILE_PLNOVS, 29, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BOSS_GOAL_JUMP
    { FILE_PLNOVS, 30, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BOSS_GOAL_OUT
    { FILE_PL2, 23, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_MEGA_JUMP_2
    { FILE_PLNOVS, 31, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_ROPE_WAIT
    { FILE_PLNOVS, 32, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_ROPE_JUMP_END
    { FILE_PL2, 26, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },           // ANIM_ZERO_G_WALK
    { FILE_PL2, 24, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_ZERO_G_JUMP
    { FILE_PL2, 25, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },           // ANIM_ZERO_G_JUMP_2
    { FILE_PL2, 27, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_ZERO_G_JUMP_END
    { FILE_PL2, 28, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_SPIN_JUMP_OFF
    { FILE_PL2, 29, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_SPIN_JUMP_START
    { FILE_PL2, 30, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_SHELL_IN
    { FILE_PL2, 31, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },           // ANIM_STAR_ROLL
    { FILE_PLNOVS, 33, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_FENCE_CLIMB
    { FILE_PLNOVS, 34, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_FENCE_WAIT
    { FILE_PLNOVS, 35, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_ELECTRIC_DAMAGE_1
    { FILE_PLNOVS, 36, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_ELECTRIC_DAMAGE_2
    { FILE_PLNOVS, 37, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_FENCE_ATTACK
    { FILE_PLNOVS, 38, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_FENCE_CLIMB_SIDE
    { FILE_PLNOVS, 39, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_WALL_JUMP_1
    { FILE_PLNOVS, 40, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_WALL_JUMP_2
    { FILE_PLNOVS, 41, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_WALL_JUMP_END
    { FILE_PLNOVS, 42, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_JUMP_HANG
    { FILE_PLNOVS, 66, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SWIM_WALK
    { FILE_PLNOVS, 67, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SWIM_STANDING
    { FILE_PLNOVS, 43, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_BURIED
    { FILE_PLNOVS, 44, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BURIED_END
    { FILE_PLNOVS, 45, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BURIED_START
    { FILE_PLNOVS, 46, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BURIED_DAMAGE
    { FILE_PL2, 37, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },              // ANIM_MEGA_CROUCH
    { FILE_PLNOVS, 68, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_SWIM_DEAD
    { FILE_PLNOVS, 47, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_ROPE_WAIT_2
    { FILE_PL2, 38, FrameCtrl::LOOPING, 5, HEAD_ANIM_WAIT },            // ANIM_MEGA_WAIT
    { FILE_PLNOVS, 48, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_FIND
    { FILE_PLNOVS, 49, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_FIND_LOOP
    { FILE_PLNOVS, 50, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_FIND_SURPRISE
    { FILE_PLNOVS, 51, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BOSS_KEY_GET
    { FILE_PLNOVS, 52, FrameCtrl::ONCE, 10, HEAD_ANIM_MEGA_GOAL },      // ANIM_MEGA_GOAL
    { FILE_PLNOVS, 53, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_KISS
    { FILE_PLNOVS, 54, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_FALL_WAIT
    { FILE_PLNOVS, 55, FrameCtrl::ONCE, 10, HEAD_ANIM_ESCORT },         // ANIM_ESCORT
    { FILE_PLNOVS, 56, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_SHY
    { FILE_PLNOVS, 69, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_GOAL_JUMP_END
    { FILE_PLNOVS, 70, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_BOSS_WAIT
    { FILE_PLNOVS, 71, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_BOSS_SURPRISE
    { FILE_PLNOVS, 72, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_VINE_CLIMB
    { FILE_PLNOVS, 73, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT },           // ANIM_VINE_START
    { FILE_PLNOVS, 74, FrameCtrl::LOOPING, 10, HEAD_ANIM_WAIT },        // ANIM_VINE_WAIT
    { FILE_PLNOVS, 75, FrameCtrl::ONCE, 10, HEAD_ANIM_WAIT }            // ANIM_BOWSER_JR_CLEAR
};

void Player::setHeadAnimation(u32 id)
{
    u8 character = characterID;
    if (headAnimID == id)
        return;
    headAnimID = id;
    const PlayerModel::HeadAnimation& animation = PlayerModel::headAnimations[character][headAnimID];
    void* file = FS::Cache::getFile(PlayerModel::headPatternFileIDs[character]);
    if (file == NULL)
        return;
    void* resource = NNS_G3dGetAnmByIdx(file, animation.index);
    if (resource != NULL)
        model.setHeadAnimation(resource, animation.type, animation.speed, animation.startFrame);
}

bool Player::isBodyAnimationPassing(s16 frame) const
{
    return model.animationPassing(frame);
}

fx32 Player::getBodyAnimationSpeed() const
{
    return model.getAnimationSpeed();
}

void Player::setBodyAnimationSpeed(fx32 speed)
{
    modelAnimSpeed = speed;
    model.setAnimationSpeed(speed);
}

u16 Player::getBodyAnimationFrame() const
{
    return model.getCurrentAnimationFrame();
}

void Player::setBodyAnimationFrame(u16 frame)
{
    model.setCurrentAnimationFrame(frame);
}

bool Player::isBodyAnimationCompleted() const
{
    return model.animationFinished();
}

void Player::updateAnimation()
{
    model.update();
}

void Player::setupCarryPartialAnimation(bool throwing)
{
    const CarryAnimation& animation = carryAnimations[throwing];
    void* file = FS::Cache::getFile(animation.fileID);
    if (file == NULL)
        return;
    void* resource = NNS_G3dGetAnmByIdx(file, animation.id);
    if (resource != NULL)
        model.initPartialAnimation(resource, (FrameCtrl::Type)animation.flags, 0, 0);
}

// In some animations the cap isn't on the head: then it is a model of its own.
void Player::setCapAnimation()
{
    switch (animID) {
    case ANIM_GOAL_PUT_ON_CAP:
        model.flags |= PlayerModel::RENDER_SEPARATE_CAP;
        model.cap.setAnimation(CAP_ANIM_GOAL_PUT_ON, modelID);
        break;
    case ANIM_KISS:
        model.flags |= PlayerModel::RENDER_SEPARATE_CAP;
        model.cap.setAnimation(CAP_ANIM_KISS, modelID);
        break;
    case ANIM_SHY:
        model.flags |= PlayerModel::RENDER_SEPARATE_CAP;
        model.cap.setAnimation(CAP_ANIM_SHY, modelID);
        break;
    case ANIM_ESCORT:
        model.flags &= ~PlayerModel::RENDER_SEPARATE_CAP;       // until the cutscene takes it off
        model.cap.setAnimation(CAP_ANIM_ESCORT, modelID);
        break;
    default:
        model.flags &= ~PlayerModel::RENDER_SEPARATE_CAP;
        break;
    }
}

// frame: only with FRAME_CUSTOM. With FRAME_RESTART one that runs backwards starts at its end.
void Player::setAnimation(u32 id, bool doBlend, FrameMode frameMode, fx32 speed, u16 frame)
{
    animID = id;
    modelFrameMode = frameMode;
    modelBlendFlag = doBlend;
    modelAnimSpeed = speed;
    const AnimationSet& set = animationSets[animID];

    u16 startFrame;
    switch (frameMode) {
    case FRAME_RESTART:
        startFrame = modelAnimSpeed >= 0 ? 0 : model.getAnimationFrameCount() - 1;
        break;
    case FRAME_CONTINUE:
        startFrame = model.getCurrentAnimationFrame();
        break;
    case FRAME_CUSTOM:
        startFrame = frame;
        break;
    }
    u32 blendSteps = doBlend == true ? set.blendSteps : 0;

    u32 fileID = set.fileID;
    u32 index = set.resAnimID;
    switch (animID) {
    case ANIM_WAIT:
        index = idleAnimations[characterID].id;
        fileID = idleAnimations[characterID].fileID;
        break;
    case ANIM_WALK:
        if (isShell()) {
            index = SHELL_WALK;
            fileID = FILE_PL2;
        } else {
            index = walkAnimations[characterID].id;
            fileID = walkAnimations[characterID].fileID;
        }
        break;
    case ANIM_RUN:
        if (isShell()) {
            index = SHELL_RUN;
            fileID = FILE_PL2;
        } else {
            index = runAnimations[characterID].id;
            fileID = runAnimations[characterID].fileID;
        }
        break;
    case ANIM_DASH:
        if (isShell()) {
            index = SHELL_DASH;
            fileID = FILE_PL2;
        }
        break;
    case ANIM_DASH_2:
        if (isShell()) {
            index = SHELL_DASH_2;
            fileID = FILE_PL2;
        }
        break;
    case ANIM_JUMP_END:
        if (modelID == PlayerModel::MODEL_SMALL) {
            index = smallLandAnimations[characterID].id;
            fileID = smallLandAnimations[characterID].fileID;
        }
        break;
    case ANIM_GOAL_PUT_ON_CAP:
        if (isShell()) {
            index = SHELL_PUT_ON_CAP;
            fileID = FILE_PL2;
        }
        break;
    }

    void* file = FS::Cache::getFile(fileID);
    if (file != NULL) {
        void* resource = NNS_G3dGetAnmByIdx(file, index);
        if (resource != NULL)
            model.setBodyAnimation(resource, blendSteps, (FrameCtrl::Type)set.flags, modelAnimSpeed, startFrame);
    }
    setHeadAnimation(set.headAnimID);
    setCapAnimation();
}

Object* Player::construct()
{
    return new Player;
}
