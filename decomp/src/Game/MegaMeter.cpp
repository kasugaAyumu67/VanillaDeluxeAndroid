// ov054
#include "Game/MegaMeter.hpp"
#include "Actors/Item.hpp"
#include "Entity/Actor.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteList.hpp"
#include "Graphics/UI.hpp"
#include "Player/Player.hpp"

#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

#ifdef NSMB_PC
// Empty: the room it had when config/pc_layout.txt was made, which save states need. The picture is the items' (onRender).
GXOamAttr MegaMeterPictures::fullPart[200];
#define ONE_UP_PICTURE 14
#endif

#define OBJECT_ITEM 0x1F

#define UI_FRAME 3                  // objects of the main screen's layout
#define UI_FILL 4

#define FIRST_PART_X (-46)          // from the frame
#define PART_DISTANCE 23
#define HIDDEN_Y (-20)
#define MOVE_SPEED 2

#define COUNT_SPEED 5
#define COUNT_SPEED_LAST 15         // once the player is small again
#define LAST_FRAMES 30

#define PART_CENTER_Y FX32(8)       // from its position

// The game tests only the first word of a pointer to a member function.
template<class T> static inline bool isSet(const T& function) { return *(const u32*)&function != 0; }

MegaMeter* MegaMeter::instance;

GXOamAttr* MegaMeter::fillPicture = MegaMeterPictures::fill;
GXOamAttr* MegaMeter::framePicture = MegaMeterPictures::frame;
GXOamAttr* MegaMeter::fullPartPicture = MegaMeterPictures::fullPart;
GXOamAttr* MegaMeter::fillPictures[FILL_COUNT + 1] = {
    MegaMeterPictures::fill0, MegaMeterPictures::fill1, MegaMeterPictures::fill2, MegaMeterPictures::fill3,
    MegaMeterPictures::fill4, MegaMeterPictures::fill5, MegaMeterPictures::fill6, MegaMeterPictures::fill7,
    MegaMeterPictures::fill8, MegaMeterPictures::fill9, MegaMeterPictures::fill10, MegaMeterPictures::fill11,
    MegaMeterPictures::fill12, MegaMeterPictures::fill13, MegaMeterPictures::fill14, MegaMeterPictures::fill15,
    MegaMeterPictures::fill16, MegaMeterPictures::fill17, MegaMeterPictures::fill18, MegaMeterPictures::fill19,
    MegaMeterPictures::full
};

MegaMeter::StepFunction MegaMeter::giveFunctions[2] = { &MegaMeter::waitToDrop, &MegaMeter::dropParts };
MegaMeter::StateFunctions MegaMeter::states[5] = {
    { &MegaMeter::beginHidden, &MegaMeter::updateHidden },
    { &MegaMeter::beginComing, &MegaMeter::updateComing },
    { NULL, &MegaMeter::updateCounting },
    { NULL, &MegaMeter::updateLeaving },
    { &MegaMeter::beginGiving, &MegaMeter::updateGiving }
};

const ObjectProfile MegaMeter::profile = { MegaMeter::construct, 0xA0, 6 };

s32 MegaMeter::onDestroy()
{
    instance = NULL;
    return 1;
}

#ifdef NSMB_PC
#define FRAME_FROM_MIDDLE 4         // the frame's middle, from the DS's screen's

// In the middle of the screen, whatever shape that had when the level began or a state was saved. Where it is further down than on
// the DS, it has a longer way from above the picture.
static inline void placeMeter(MegaMeter& meter)
{
    s32 drop = PC_value(PC_HUD_METER_DROP);
    s32 left = PC_value(PC_HUD_EXTRA) != 0 ? FRAME_FROM_MIDDLE : 0;
    MegaMeter::Position place;
    UI::getObjectPosition(&place.x, UI_FRAME);
    meter.framePosition.x = place.x - left;
    meter.framePosition.y = place.y + drop * (meter.offsetY - HIDDEN_Y) / -HIDDEN_Y;
    for (s32 i = 0; i < MegaMeter::PART_COUNT; i++) {
        meter.partPositions[i].x = meter.framePosition.x + FIRST_PART_X + i * PART_DISTANCE;
        meter.partPositions[i].y = place.y + drop * (meter.fullOffsetY - HIDDEN_Y) / -HIDDEN_Y;
    }
    UI::getObjectPosition(&place.x, UI_FILL);
    meter.fillPosition.x = place.x - left;
    meter.fillPosition.y = place.y + drop * (meter.offsetY - HIDDEN_Y) / -HIDDEN_Y;
}
#endif

s32 MegaMeter::onRender()
{
#ifdef NSMB_PC
    if ((visible || fullParts != 0) && UI::bncl != NULL)
        placeMeter(*this);
    fullPartPicture = Item::pictures[ONE_UP_PICTURE];
#endif
    if (fullParts != 0) {
        Vec2 scale(OAM::zoomScaleX, OAM::zoomScaleY);
        for (s32 i = 0; i < PART_COUNT; i++) {
            if (fullParts & 1 << i) {
                OAM::draw(fullPartPicture, partPositions[i].x, fullOffsetY + partPositions[i].y, OAM::FLAGS_NONE, 0, 0,
                          &scale, 0, NULL, OAM::SETTINGS_NONE);
            }
        }
    }
    if (visible) {
#ifdef NSMB_PC
        PC_hudDrawn |= 1 << PC_HUD_MEGA_METER;
#endif
        OAM::draw(fillPicture, fillPosition.x, fillPosition.y + offsetY, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
                  OAM::SETTINGS_NONE);
        OAM::draw(framePicture, framePosition.x, framePosition.y + offsetY, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
                  OAM::SETTINGS_NONE);
    }
    return 1;
}

s32 MegaMeter::onUpdate()
{
    if (Stage::paused)
        return 1;
    if (timer > 0)
        timer--;
    if (isSet(updateFunction))
        (this->*updateFunction)();
    if (isSet(giveFunction))
        (this->*giveFunction)();
    return 1;
}

void MegaMeter::dropParts()
{
    if ((u8)droppedPart < PART_COUNT)
        fullParts &= ~(1 << droppedPart);
    droppedPart = NO_PART;
    if (fullParts == 0) {
        setGiveStep(GIVE_NOTHING);
        return;
    }
    // Where the picture's upper left corner is in the level.
    u32 playerID = Game::localPlayerID;
    fx32 zoom = Stage::cameraZoom[playerID];
    fx32 left = Stage::cameraX[playerID];
    fx32 top = -Stage::cameraY[playerID] + (PART_CENTER_Y - FX_Mul(OAM::zoomScaleY, PART_CENTER_Y));
    for (s32 i = 0; i < PART_COUNT; i++) {
        if (!(fullParts & 1 << i))
            continue;
        Vec3 position(left, top, FX32(256));
        position.y -= FX_Mul(FX32(fullOffsetY + partPositions[i].y) + PART_CENTER_Y, zoom);
        position.x += FX_Mul(FX32(partPositions[i].x), zoom);
        (this->*dropFunction)(position, i);
        droppedPart = i;
        return;
    }
}

// When the stage is over: to the player.
void MegaMeter::throwOneUp(const Vec3& position, s32 part)
{
    Vec3 velocity(0, FX32(6), FX32(256));
    getThrowVelocity(velocity, position, part);
    Item::spawnOneUp(position, (const Vec2&)velocity);
}

void MegaMeter::dropOneUp(const Vec3& position, s32)
{
    Actor::spawnActor(OBJECT_ITEM, ITEM_ONE_UP | Item::SETTING_DROP | Item::SETTING_FIXED_DROP | ITEM_IN_FRONT, &position,
                      NULL, NULL, NULL);
}

void MegaMeter::getThrowVelocity(Vec3& velocity, const Vec3& position, s32 part)
{
    Vec3 result(0, FX32(1), FX32(256));
    Player* player = Game::getLocalPlayer();
    if (player != NULL) {
        fx32 distance = player->position.x - position.x;
        if (distance > 0)
            result.x++;
        else if (distance < 0)
            result.x--;
        result.y += (part - 1) * FX32(0.25);
    }
    velocity = result;
}

void MegaMeter::waitToDrop()
{
    fullOffsetY = offsetY;
    if (timer != 0)
        return;
    droppedPart = NO_PART;
    setGiveStep(GIVE_DROPS);
}

void MegaMeter::updateGiving()
{
    if (timer > 0) {
        visible = (visible + 1) & 1;
        return;
    }
    setState(STATE_HIDDEN);
}

bool MegaMeter::beginGiving()
{
    if (!(Stage::endFlags & Stage::END_ANY_PLAYER))
        dropFunction = &MegaMeter::dropOneUp;
    else
        dropFunction = &MegaMeter::throwOneUp;
    return true;
}

void MegaMeter::updateLeaving()
{
    if (timer != 0)
        return;
    if (offsetY > HIDDEN_Y)
        offsetY -= MOVE_SPEED;
    if (offsetY == HIDDEN_Y)
        setState(STATE_HIDDEN);
}

void MegaMeter::updateCounting()
{
    if (Game::getLocalPlayer()->constrainedMovement == PlayerBase::CONSTRAINED_DAMAGED) {
        setState(STATE_LEAVES);
        return;
    }
    s16 playerScore = Game::getMegaDestructionScore(Game::localPlayerID);
    bool shrunkAtEnd = false;
    if (Stage::endFlags & Stage::END_ANY_PLAYER) {
        if (Game::getLocalPlayer()->currentPowerup != POWERUP_MEGA)
            shrunkAtEnd = true;
    }
    bool over = Game::getMegaTimer(Game::localPlayerID) == 0;
    bool last = shrunkAtEnd || over;
    if (score < playerScore) {
        score += last ? COUNT_SPEED_LAST : COUNT_SPEED;
        if (score > playerScore)
            score = playerScore;
    }
    updateFill();
    if (!last)
        return;
    if (timer == 0)
        timer = LAST_FRAMES;
    if (score != playerScore)
        return;
    if (findFullParts()) {
        setState(STATE_GIVES);
        setGiveStep(GIVE_WAITS);
    }
    else {
        setState(STATE_LEAVES);
    }
}

void MegaMeter::updateComing()
{
    if (offsetY < 0)
        offsetY += MOVE_SPEED;
    if (offsetY == 0)
        setState(STATE_COUNTS);
}

bool MegaMeter::beginComing()
{
    visible = true;
    return true;
}

void MegaMeter::updateHidden()
{
    if (Game::getMegaTimer(Game::localPlayerID) <= 0)
        return;
    if (Game::getLocalPlayer()->constrainedMovement == PlayerBase::CONSTRAINED_DAMAGED)
        return;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    setState(STATE_COMES);
}

bool MegaMeter::beginHidden()
{
    score = 0;
    drawnScore = 0;
    visible = false;
    unk87 = 0;
    clearFill();
    unk86 = 0;
    return true;
}

void MegaMeter::setGiveStep(s32 step)
{
    if (step >= GIVE_NOTHING)
        giveFunction = NULL;
    else
        giveFunction = giveFunctions[step];
}

void MegaMeter::setState(s32 state)
{
    const StateFunctions& functions = states[state];
    if (isSet(functions.begin) && !(this->*functions.begin)())
        return;
    updateFunction = functions.update;
}

bool MegaMeter::findFullParts()
{
    s32 count = score / PART_SCORE;
    if (count > PART_COUNT)
        count = PART_COUNT;
    bool found = false;
    if (count > 0) {
        found = true;
        for (s32 i = 0; i < count; i++)
            fullParts |= 1 << i;
    }
    return found;
}

void MegaMeter::updateFill()
{
    if (drawnScore == score)
        return;
    s32 count = score / PART_SCORE;
    s32 rest = score % PART_SCORE;
    if (count > PART_COUNT)
        count = PART_COUNT;
    GXOamAttr* sprite = fillPicture;
    const GXOamAttr* full = fillPictures[FILL_COUNT];
    for (s32 i = 0; i < count; i++) {
        sprite->tile = full->tile;
        sprite->palette = full->palette;
        sprite++;
    }
    if (count < PART_COUNT) {
        const GXOamAttr* picture = fillPictures[rest / (PART_SCORE / FILL_COUNT)];
        sprite->tile = picture->tile;
        sprite->palette = picture->palette;
    }
    drawnScore = score;
}

void MegaMeter::clearFill()
{
    GXOamAttr* sprite = fillPicture;
    const GXOamAttr* empty = fillPictures[0];
    for (s32 i = 0; i < PART_COUNT; i++) {
        sprite->tile = empty->tile;
        sprite->palette = empty->palette;
        sprite++;
    }
}

s32 MegaMeter::onCreate()
{
    instance = this;
    Position position;
    UI::getObjectPosition(&position.x, UI_FRAME);
    framePosition = position;
    UI::getObjectPosition(&position.x, UI_FILL);
    fillPosition = position;
    for (s32 i = 0; i < PART_COUNT; i++) {
        partPositions[i].x = framePosition.x + FIRST_PART_X + i * PART_DISTANCE;
        partPositions[i].y = framePosition.y;
    }
    offsetY = HIDDEN_Y;
    fullOffsetY = 0;
    setState(STATE_HIDDEN);
    setGiveStep(GIVE_NOTHING);
    fullParts = 0;
    timer = 0;
    return 1;
}

MegaMeter::~MegaMeter()
{
}

MegaMeter::MegaMeter()
{
}

Object* MegaMeter::construct()
{
    return new MegaMeter;
}
