// ov010
#include "Game/AnimatedTiles.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

const u8 AnimatedTiles::brickDurations[FRAME_COUNT] = { 50, 6, 6, 6 };
const u8 AnimatedTiles::questionBlockDurations[FRAME_COUNT] = { 12, 8, 8, 8 };

u8 AnimatedTiles::coinFrame;
u8 AnimatedTiles::brickFrame;
u8 AnimatedTiles::brickTimer;
u8 AnimatedTiles::coinTimer;
u8 AnimatedTiles::questionBlockTimer;
u8 AnimatedTiles::questionBlockFrame;
Vec3s AnimatedTiles::coinRotation;
Vec3s AnimatedTiles::questionBlockRotation;

bool AnimatedTiles::update()
{
    coinFrame = coinTimer / 8;
    if (coinFrame >= FRAME_COUNT)
        coinFrame -= FRAME_COUNT;
    coinRotation.y = coinTimer * 0x400;
    coinTimer++;
    if (coinTimer >= 64)
        coinTimer = 0;

    questionBlockTimer--;
    if (questionBlockTimer == 0) {
        questionBlockFrame++;
        if (questionBlockFrame >= FRAME_COUNT) {
            questionBlockFrame = 0;
            questionBlockRotation.y += 0x3FFF;      // the steps don't add up to a quarter: round up to the next one
            questionBlockRotation.y &= 0xC000;
        }
        questionBlockTimer = questionBlockDurations[questionBlockFrame];
    }
    if (questionBlockFrame != 0)
        questionBlockRotation.y += 0x4000 / 24;

    brickTimer--;
    if (brickTimer == 0) {
        brickFrame++;
        if (brickFrame >= FRAME_COUNT)
            brickFrame = 0;
        brickTimer = brickDurations[brickFrame];
    }
#ifdef NSMB_PC
    // For pictures with more steps than the DS's four. A coin looks the same after half a turn; a ? block stands still for its
    // first frame, a brick until it is about to shine.
    static const u8 questionStarts[FRAME_COUNT] = { 0, 12, 20, 28 };
    static const u8 brickStarts[FRAME_COUNT] = { 0, 50, 56, 62 };
    s32 coin = ((coinTimer + 63) & 31) * 8;
    s32 question = (questionStarts[questionBlockFrame] + questionBlockDurations[questionBlockFrame] - questionBlockTimer - 12) * 256 / 24;
    s32 brick = (brickStarts[brickFrame] + brickDurations[brickFrame] - brickTimer - 36) * 256 / 32;
    PC_shared.values[PC_OUT_LOOPS] = coin | (question < 0 ? 0 : question) << 8 | (brick < 0 ? 0 : brick) << 16;
#endif
    return true;
}

AnimatedTiles::~AnimatedTiles()
{
}

AnimatedTiles::AnimatedTiles()
{
    coinRotation.x = 0;
    coinRotation.y = 0;
    coinRotation.z = 0;
    coinTimer = 0;
    coinFrame = 0;
    questionBlockRotation.x = 0;
    questionBlockRotation.y = 0;
    questionBlockRotation.z = 0;
    questionBlockFrame = 0;
    questionBlockTimer = questionBlockDurations[0];
    brickFrame = 0;
    brickTimer = brickDurations[0];
}
