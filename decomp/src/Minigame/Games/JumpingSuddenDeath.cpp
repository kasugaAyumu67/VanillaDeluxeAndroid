// ov129
#include "Minigame/Games/JumpingSuddenDeath.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/G3d.hpp"

namespace Minigame {

#define FILE_BACKGROUND_TILES 0xEA00    // of vs_step_on.narc
#define FILE_BACKGROUND_PALETTE 0xEA01
#define FILE_BACK_MAP 0xEA02
#define FILE_FRONT_MAP 0xEA03
#define FILE_GROUND_MAP 0xEA04
#define FILE_SPRITE_PALETTE 0xEA05
#define FILE_SPRITE_TILES 0xEA06
#define SPRITE_PALETTE_SIZE 0x80
#define BACKGROUND_TILES_START 0x3800
#define GROUND_MAP_START 0x800          // the lower half of the background; the upper one is empty

// The two animated tiles of the ground and the four places where they are in its map, on the left and on the right.
#define GROUND_TILE_ENTRY 0x31D0
#define GROUND_TILE_ENTRY_2 0x31F0
#define GROUND_PLACE(x, y) (((y) + 32) * 32 + (x))

#define LOWER_CAMERA_Y -FX32(100)
#define UPPER_CAMERA_Y FX32(130)
#define HALF_FIELD_OF_VIEW 0x800

#define NAME_BLINK_FRAMES 48
#define GROUND_STEP FX32(8)
#define MAX_GROUND_TOP FX32(124)

const u32 JumpingSuddenDeath::archives[] = {
    FS::Archive::ARCHIVE_MG_MARIO_MODEL, FS::Archive::ARCHIVE_P_HEYHO, FS::Archive::ARCHIVE_VS_STEP_ON,
    FS::Archive::ARCHIVE_END
};

GameProfile jumpingSuddenDeathProfile = {
    JumpingSuddenDeath::create, SCENE_VS_JUMPING_SUDDEN_DEATH, SCENE_VS_JUMPING_SUDDEN_DEATH,
    GameScene::MUSIC_STARTS_OVER, Sound::BGM_MINIMUTEKI, JumpingSuddenDeath::archives
};

// ---------------------------------------------------------------- pictures

static GXOamAttr versusUpArrow[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 30, 0) };
GXOamAttr* JumpingSuddenDeath::arrowPicture = versusUpArrow;

static GXOamAttr versusMarioHead[] = {
    SPRITE(-15, -12, SPRITE_16X16, 21, 1), SPRITE(1, -12, SPRITE_8X16, 23, 1), SPRITE(-15, 4, SPRITE_16X8, 18, 1),
    LAST_SPRITE(1, 4, SPRITE_8X8, 20, 1)
};
static GXOamAttr versusLuigiHead[] = {
    SPRITE(-15, 4, SPRITE_16X8, 50, 3), SPRITE(1, 4, SPRITE_8X8, 52, 3), SPRITE(-15, -12, SPRITE_16X16, 15, 3),
    LAST_SPRITE(1, -12, SPRITE_8X16, 17, 3)
};
GXOamAttr* JumpingSuddenDeath::headPictures[2] = { versusMarioHead, versusLuigiHead };

static GXOamAttr versusMissed[] = {
    SPRITE(-32, -8, SPRITE_32X16, 0, 0), LAST_SPRITE(0, -8, SPRITE_32X16, 4, 0)
};
static GXOamAttr versusMissed2[] = {
    SPRITE(24, -8, SPRITE_16X16, 26, 0), SPRITE(-40, -8, SPRITE_32X16, 0, 0), LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};
static GXOamAttr versusMissed3[] = {
    SPRITE(24, -8, SPRITE_16X16, 28, 0), SPRITE(-40, -8, SPRITE_32X16, 0, 0), LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};
static GXOamAttr versusMissed1[] = {
    SPRITE(24, -8, SPRITE_16X16, 24, 0), SPRITE(-40, -8, SPRITE_32X16, 0, 0), LAST_SPRITE(-8, -8, SPRITE_32X16, 4, 0)
};
GXOamAttr* JumpingSuddenDeath::missedPictures[LIFE_COUNT] = { versusMissed1, versusMissed2, versusMissed3 };
GXOamAttr* JumpingSuddenDeath::missedPicture = versusMissed;

// ---------------------------------------------------------------- "Missed"

void JumpingSuddenDeath::MissedText::draw()
{
    fx32 offset = FX_Mul(swing, FX_SinIdx((u16)angle));
    drawPictureOnLower(missedPicture, (position.x + offset) >> 12, position.y >> 12, OWN_PALETTE, OWN_PRIORITY);
}

void JumpingSuddenDeath::MissedText::update()
{
    angle += 0x200;
    swing = FX_Mul(swing, swingFactor);
    velocity.y -= FX32(0.01171875);
    Math::stepFx<fx32>(swingFactor, FX32(0.5), 16);
    if (Math::step<s16>(timer, 0, 1)) {
        remove();
        used = false;
        return;
    }
    position.x += velocity.x;
    position.y += velocity.y;
}

void JumpingSuddenDeath::MissedText::setup(Vec2 position_, s16 player_)
{
    position.x = position_.x;
    position.y = position_.y;
    position.x = Math::atMost(Math::atLeast(position.x, FX32(32)), FX32(224));
    velocity.x = 0;
    velocity.y = FX32(-0.25);
    angle = 0;
    swingFactor = FX32(1);
    swing = FX32(48);
    player = player_;
    used = true;
    timer = 150;
}

void JumpingSuddenDeath::loseLife(const Vec2& position, s16 player)
{
    JumpingSuddenDeath* game = (JumpingSuddenDeath*)current;
    if (game->lives[player] != 0)
        game->lives[player]--;
    game->missedTextPool.spawn(position, player);
}

// ---------------------------------------------------------------- the game

JumpingSuddenDeath::~JumpingSuddenDeath()
{
}

bool JumpingSuddenDeath::commitFrame()
{
    if (!VersusGameDouble3D::commitFrame())
        return false;
    if (screen3D == ON_LOWER) {         // the backgrounds are the upper screen's
        s32 y = backgroundY >> 12;
        setBG2Offset(0, y);
        G2_SetBG2Offset(0, y);
        y >>= 1;
        setBG3Offset(0, y);
        G2_SetBG3Offset(0, y);
        visiblePlanes &= ~GX_PLANE_BG1;
    } else {
        s32 groundY = groundTop >> 12;
        s32 y = (backgroundY >> 12) + GX_LCD_HEIGHT + getScreenGap();
        s32 backY = (backgroundY >> 13) + GX_LCD_HEIGHT + getScreenGap();
        setBG2Offset(0, y);
        G2_SetBG2Offset(0, y);
        setBG3Offset(0, backY);
        G2_SetBG3Offset(0, backY);

        u16* left = (u16*)G2_GetBG1ScrPtr();
        u16* right = (u16*)G2_GetBG1ScrPtr();
        s32 frame = groundFrame >> 12;
        left[GROUND_PLACE(2, 25)] = GROUND_TILE_ENTRY + frame;
        right[GROUND_PLACE(29, 25)] = GROUND_TILE_ENTRY + frame;
        left[GROUND_PLACE(2, 26)] = GROUND_TILE_ENTRY_2 + frame;
        right[GROUND_PLACE(29, 26)] = GROUND_TILE_ENTRY_2 + frame;
        visiblePlanes |= GX_PLANE_BG1;
        groundY += 240;
        setBG1Offset(0, groundY);
        G2_SetBG1Offset(0, groundY);
    }
    return true;
}

s32 JumpingSuddenDeath::onDestroy()
{
    return 1;
}

s32 JumpingSuddenDeath::onRender()
{
    drawLives();
    missedTextPool.draw();
    cursors.draw();
    setupLight();
    VersusJumpers::draw();
    return 1;
}

void JumpingSuddenDeath::drawLives()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        s32 leftCount = lives[i];
        if (leftCount < LIFE_COUNT && blinkTimers[i][leftCount] & 8)
            continue;
        s32 right = i & 1;
        s32 x = right ? 192 : 32;
        s32 y = i & 2 ? -144 - getScreenGap() : -184 - getScreenGap();
        y += namesY >> 12;
        drawPlayerName(i, x, y, ON_BOTH, OWN_PRIORITY);
        y += 16;
        x -= 8;
        for (s32 life = 0; life < LIFE_COUNT; life++) {
            if (life >= leftCount)
                drawSpriteOnBoth(pictures[CROSS], x, y, NULL);
            else
                drawPictureOnBoth(headPictures[right], x, y, OWN_PALETTE, OWN_PRIORITY);
            x += 18;
        }
    }
}

void JumpingSuddenDeath::updateLives()
{
    bool lastLost = false;              // and has blinked
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        for (s32 life = 0; life < LIFE_COUNT; life++) {
            if (lives[i] <= life && Math::step<s16>(blinkTimers[i][life], 0, 1) && life == 0)
                lastLost = true;
        }
    }
    if (lastLost && !Math::stepFx<fx32>(namesY, FX32(GX_LCD_HEIGHT + getScreenGap()), namesSpeed))
        namesSpeed += FX32(0.125);
}

void JumpingSuddenDeath::setupLight()
{
    Vec3 direction(0, 0, FX32(-0.998046875));
    direction.applyRotYZ(0);
    direction.applyRotXZ(0x3000);
    NNS_G3dGlbLightColor(0, GX_COLOR_WHITE);
    NNS_G3dGlbLightVector(0, direction.x, direction.y, direction.z);
}

s32 JumpingSuddenDeath::onUpdate()
{
    updateLives();
    missedTextPool.update();
    cursors.update();
    (this->*updateFunction)();
    return 1;
}

void JumpingSuddenDeath::updateNothing()
{
}

void JumpingSuddenDeath::updateLeaving()
{
    if (VersusJumpers::areAllHidden() && namesY == FX32(GX_LCD_HEIGHT + getScreenGap())) {
        if (lives[Net::localAid] != 0) {
            startEndSequence(VersusEndSequence::WIN);
        } else {
            bool draw = true;           // all have lost the last life at the same time
            for (s32 i = 1; i < Touch::CONSOLE_COUNT; i++) {
                if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && lives[0] != lives[i]) {
                    draw = false;
                    break;
                }
            }
            startEndSequence(draw ? VersusEndSequence::DRAW : VersusEndSequence::LOSE);
        }
        setState(&JumpingSuddenDeath::updateNothing);
    }
    VersusJumpers::update();
}

void JumpingSuddenDeath::updateEnd()
{
    VersusJumpers::update();
    if (Math::step<s16>(timer, 0, 1))
        setState(&JumpingSuddenDeath::updateLeaving);
}

void JumpingSuddenDeath::startEnd()
{
    Sound::lowerMusic();
    timer = 90;
    cursors.disable(ALL_PLAYERS);
    u8 winners[Touch::CONSOLE_COUNT] = { false, false, false, false };
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && lives[i] != 0)
            winners[i] = true;
    }
    VersusJumpers::leaveAll(winners);
    setState(&JumpingSuddenDeath::updateEnd);
}

inline void JumpingSuddenDeath::animateGround()
{
    if (Math::stepFx<fx32>(groundFrame, FX32(4), FX32(0.25)))
        groundFrame = 0;
}

void JumpingSuddenDeath::updatePlay()
{
    animateGround();
    Math::stepFx<fx32>(groundTop, groundTarget, FX32(0.03125));
    moveDown();
    VersusJumpers::update();
    if (Math::step<s16>(groundTimer, 0, 1)) {
        Sound::playGameSFX(Sound::SFX_MGS_TGRNDUP);
        Math::stepFx<fx32>(groundTarget, MAX_GROUND_TOP, GROUND_STEP);
        groundTimer = 480;
    }
    if (Math::step<s16>(speedTimer, 270, 1)) {
        speedTimer = 0;
        Math::stepFx<fx32>(speed, MAX_SPEED, FX32(0.078125));
        VersusJumpers::setSpeed(speed);
    }

    s32 leftCount = 0;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (Net::consoleStates[i] & Net::CONSOLE_PAIRED && lives[i] != 0)
            leftCount++;
    }
    if (leftCount < 2)
        startEnd();
}

void JumpingSuddenDeath::startPlay()
{
    timer = 240;
    cursors.enable(ALL_PLAYERS);
    setState(&JumpingSuddenDeath::updatePlay);
}

void JumpingSuddenDeath::updateIntro()
{
    animateGround();
    fx32 distance = groundTop - groundTarget;
    fx32 step = FX32(2.5);
    if (distance < FX32(4))
        step = FX32(0.625);
    else if (distance < FX32(8))
        step = FX32(1.25);
    else if (distance < FX32(16))
        step = FX32(1.875);
    bool arrived = Math::stepFx<fx32>(groundTop, groundTarget, step);
    backgroundY -= step >> 1;
    moveDown();
    if (Math::step<s16>(timer, 0, 1) && arrived) {
        VersusJumpers::startJumps();
        startPlay();
    }
}

void JumpingSuddenDeath::startIntro()
{
    timer = 120;
    unk1716 = 60;
    speedTimer = 0;
    groundTimer = 1200;
    backgroundY = FX32(256);
    unk16FC = FX32(4);
    unk1700 = 0;
    speed = FIRST_SPEED;
    groundTop = FX32(256);
    groundTarget = 0;
    setState(&JumpingSuddenDeath::updateIntro);
}

void JumpingSuddenDeath::moveDown()
{
    fx32 offset = FX_Mul(FX_Mul(speed, speed), FX32(-0.1875));
    if (offset < FX32(-2.5))
        offset = FX32(-2.5);
    for (s32 i = 0; i < JUMPER_COUNT; i++) {
        VersusJumper* jumper = &jumpers[i];
        if (!(Net::consoleStates[jumper->getPlayer()] & Net::CONSOLE_PAIRED))
            continue;
        if (!jumper->isInState(&VersusJumper::updateMiss) && !jumper->isInState(&VersusJumper::updateBurn))
            ((Vec3*)jumper->getPosition())->y += offset;
    }
    backgroundY += offset;
    VersusJumpers::groundY = 188 - (groundTop >> 12);
}

s32 JumpingSuddenDeath::onCreate()
{
    void* tiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);
    loadBackgrounds();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_BG1 | GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    G2_SetBG0Priority(1);

    // So far away that a pixel of the world is one on the screen.
    fx32 distance = FX_Div(FX32(GX_LCD_HEIGHT), FX_SinIdx(HALF_FIELD_OF_VIEW * 2));
    lowerCamera->target.x = 0;
    lowerCamera->target.y = LOWER_CAMERA_Y;
    lowerCamera->target.z = 0;
    lowerCamera->position.x = 0;
    lowerCamera->position.y = 0;
    lowerCamera->position.z = distance;
    lowerCamera->halfFieldOfView = HALF_FIELD_OF_VIEW;
    lowerCamera->apply();
    upperCamera->target.x = 0;
    upperCamera->target.y = UPPER_CAMERA_Y;
    upperCamera->target.z = 0;
    upperCamera->position.x = 0;
    upperCamera->position.y = 0;
    upperCamera->position.z = distance;
    upperCamera->halfFieldOfView = HALF_FIELD_OF_VIEW;
    upperCamera->apply();

    missedTextPool.setup(missedTexts, sizeof(MissedText), MISS_MARK_COUNT);
    if (!VersusJumpers::create(jumpers, Net::connectedConsoleCount))
        return 0;
    setScreenGap(16);
    cursors.init();
    cursors.followTouch(ALL_PLAYERS);
    restart(VersusEndSequence::NONE);
    return 1;
}

void JumpingSuddenDeath::loadBackgrounds()
{
    void* tiles = FS::loadExtFile(FILE_BACKGROUND_TILES);
    void* backMap = FS::loadExtFile(FILE_BACK_MAP);
    void* frontMap = FS::loadExtFile(FILE_FRONT_MAP);
    void* groundMap = FS::loadExtFile(FILE_GROUND_MAP);
    void* palette = FS::loadExtFile(FILE_BACKGROUND_PALETTE);
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(2, 0, 0, 2, 0));
    G2_BG3Mosaic(false);
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), BACKGROUND_TILES_START);
    MI_UncompressLZ16(tiles, (u8*)G2_GetBG3CharPtr() + BACKGROUND_TILES_START);
    MI_UncompressLZ16(backMap, G2_GetBG3ScrPtr());
    G2_SetBG2Priority(2);
    G2_SetBG2Control(GX_BGCNT(2, 0, 4, 2, 0));
    G2_BG2Mosaic(false);
    MI_UncompressLZ16(frontMap, G2_GetBG2ScrPtr());
    G2_SetBG1Priority(2);
    G2_SetBG1Control(GX_BGCNT(2, 0, 8, 2, 0));
    MIi_CpuClear16(0, G2_GetBG1ScrPtr(), GROUND_MAP_START);
    MI_UncompressLZ16(groundMap, (u8*)G2_GetBG1ScrPtr() + GROUND_MAP_START);
    GX_LoadBGPltt(palette, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(backMap);
    FS::unloadFile(groundMap);
    FS::unloadFile(frontMap);
    FS::unloadFile(palette);
}

bool JumpingSuddenDeath::isEndingDone(s32)
{
    return true;
}

void JumpingSuddenDeath::restart(s32)
{
    VersusJumpers::showArrows();
    VersusJumpers::reset();
    VersusJumpers::baseGravity = FX32(0.046875);
    VersusJumpers::setSpeed(FIRST_SPEED);
    VersusJumpers::onMiss = onMiss;
    VersusJumpers::burning = true;
    VersusJumpers::arrowPicture = arrowPicture;
    missedTextPool.clear();
    cursors.reset();
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        lives[i] = LIFE_COUNT;
        for (s32 life = 0; life < LIFE_COUNT; life++)
            blinkTimers[i][life] = NAME_BLINK_FRAMES;
    }
    namesY = 0;
    namesSpeed = 0;
    groundFrame = 0;
    groundTop = 0;
    groundTarget = 0;
    startIntro();
}

void JumpingSuddenDeath::onMiss(VersusJumper* jumper)
{
    Vec2 position = jumper->getScreenPosition();
    Vec2 place(position.x, FX32(GX_LCD_HEIGHT));
    loseLife(place, jumper->getPlayer());
}

Object* JumpingSuddenDeath::create()
{
    return new JumpingSuddenDeath;
}

}
