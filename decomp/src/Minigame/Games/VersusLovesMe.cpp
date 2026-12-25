// ov129
#include "Minigame/Games/VersusLovesMe.hpp"
#include "Graphics/SpriteList.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Wifi.hpp"
#include "System/App.hpp"

namespace Minigame {

#define FILE_LOWER_TILES 0xD600         // of mg_flower.narc
#define FILE_LOWER_PALETTE 0xD601
#define FILE_LOWER_SCREEN 0xD602
#define FILE_UPPER_TILES 0xD603
#define FILE_UPPER_PALETTE 0xD604
#define FILE_UPPER_SCREEN 0xD605
#define FILE_SPRITE_PALETTE 0xE500      // of vs_flower.narc
#define FILE_SPRITE_TILES 0xE501

#define TOUCH_DISTANCE FX32(24)         // from the middle of a petal
#define FACE_FRAMES 60
#define GRAVITY FX32(0.0625)
#define MAX_FALL_SPEED FX32(4)

const u32 VersusLovesMe::archives[] = {
    FS::Archive::ARCHIVE_MG_FLOWER, FS::Archive::ARCHIVE_VS_FLOWER, FS::Archive::ARCHIVE_FLOWER_YOSHI,
    FS::Archive::ARCHIVE_END
};

GameProfile versusLovesMeProfile = {
    VersusLovesMe::create, SCENE_VS_LOVES_ME, SCENE_VS_LOVES_ME, GameScene::MUSIC_GOES_ON, Sound::BGM_MINIHANA,
    VersusLovesMe::archives
};

// ---------------------------------------------------------------- pictures

static GXOamAttr versusFace4[] = { LAST_SPRITE(-40, -32, SPRITE_64X64, 256, 1) };
static GXOamAttr versusFace3[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 24, 1) };
static GXOamAttr versusFace2[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 16, 0) };
static GXOamAttr versusFace1[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 8, 0) };
static GXOamAttr versusFace0[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 0, 0) };

GXOamAttr* VersusLovesMe::facePictures[FACE_COUNT] = {
    versusFace0, versusFace1, versusFace2, versusFace3, versusFace4
};

// The same petal in five colors.
static GXOamAttr versusPetalLovesMe0[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 5) };
static GXOamAttr versusPetalLovesMe1[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 4) };
static GXOamAttr versusPetalLovesMeNot0[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 7) };
static GXOamAttr versusPetalLovesMeNot1[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 6) };
static GXOamAttr versusPetal[] = { LAST_SPRITE(-32, -32, SPRITE_64X64, 264, 2) };

static const SpriteAnimation::Frame versusLovesMeNotFrames[] = {
    { versusPetal, 2, 0 }, { versusPetalLovesMeNot1, 2, 0 }, { versusPetalLovesMeNot0, 2, 0 }
};
static const SpriteAnimation::Frame versusLovesMeFrames[] = {
    { versusPetal, 2, 0 }, { versusPetalLovesMe0, 2, 0 }, { versusPetalLovesMe1, 2, 0 }
};

const SpriteAnimation::Data VersusLovesMe::lovesMeNotData = { versusLovesMeNotFrames, 3 };
const SpriteAnimation::Data VersusLovesMe::lovesMeData = { versusLovesMeFrames, 3 };

// How many petals the player has picked: a small petal and "x0" to "x3".
static GXOamAttr versusPickCount2[] = {
    SPRITE(16, -8, SPRITE_8X16, 340, 3), SPRITE(-3, -16, SPRITE_16X16, 282, 3), SPRITE(5, -9, SPRITE_16X16, 342, 3),
    LAST_SPRITE(-17, -16, SPRITE_16X16, 286, 2)
};
static GXOamAttr versusPickCount1[] = {
    SPRITE(16, -8, SPRITE_8X16, 340, 3), SPRITE(0, -16, SPRITE_16X16, 280, 3), SPRITE(5, -9, SPRITE_16X16, 342, 3),
    LAST_SPRITE(-17, -16, SPRITE_16X16, 286, 2)
};
static GXOamAttr versusPickCount3[] = {
    SPRITE(16, -8, SPRITE_8X16, 340, 3), SPRITE(5, -9, SPRITE_16X16, 342, 3), SPRITE(-1, -16, SPRITE_16X16, 284, 3),
    LAST_SPRITE(-17, -16, SPRITE_16X16, 286, 2)
};
static GXOamAttr versusPickCount0[] = {
    SPRITE(16, -8, SPRITE_8X16, 340, 3), SPRITE(-1, -16, SPRITE_16X16, 344, 3), SPRITE(5, -9, SPRITE_16X16, 342, 3),
    LAST_SPRITE(-17, -16, SPRITE_16X16, 286, 2)
};

GXOamAttr* VersusLovesMe::pickCountPictures[MOST_PICKS + 1] = {
    versusPickCount0, versusPickCount1, versusPickCount2, versusPickCount3
};

static GXOamAttr versusPassButton0[] = {
    SPRITE(-32, -8, SPRITE_32X16, 404, 3), SPRITE(0, -8, SPRITE_32X16, 408, 3),
    SPRITE(20, -16, SPRITE_16X32, 274, 3), SPRITE(8, -16, SPRITE_16X32, 273, 3),
    SPRITE(-8, -16, SPRITE_16X32, 273, 3), SPRITE(-24, -16, SPRITE_16X32, 273, 3),
    LAST_SPRITE(-36, -16, SPRITE_16X32, 272, 3)
};
static GXOamAttr versusPassButton1[] = {
    SPRITE(-32, -8, SPRITE_32X16, 468, 7), SPRITE(0, -8, SPRITE_32X16, 472, 7),
    SPRITE(20, -16, SPRITE_16X32, 402, 6), SPRITE(8, -16, SPRITE_16X32, 401, 6),
    SPRITE(-8, -16, SPRITE_16X32, 401, 6), SPRITE(-24, -16, SPRITE_16X32, 401, 6),
    LAST_SPRITE(-36, -16, SPRITE_16X32, 400, 6)
};

GXOamAttr* VersusLovesMe::passPictures[2] = { versusPassButton0, versusPassButton1 };

// ---------------------------------------------------------------- the game

VersusLovesMe::~VersusLovesMe()
{
}

bool VersusLovesMe::hasMoreRounds() const
{
    u32 count = 3;
    switch (gameLevel) {
    case 1:
        count = 5;
        break;
    case 2:
        count = 7;
        break;
    }
    return (u32)roundCount < count;
}

void VersusLovesMe::updateGameEnd()
{
}

void VersusLovesMe::startGameEnd()
{
    showsResult = false;
    scoreboard.startFall(FX32(40));
    showAnswer(-1);
    VersusEndSequence::winX = 128;
    VersusEndSequence::winY = 128;
    VersusEndSequence::loseX = 128;
    VersusEndSequence::loseY = 128;
    if (scoreboard.isDraw()) {
        startEndSequence(VersusEndSequence::DRAW);
    } else {
        startEndSequence(VersusEndSequence::FIRST + VersusScoreboard::getPlayerPlace(Wifi::getCurrentAid()));
        if (VersusScoreboard::getPlayerPlace(Wifi::getCurrentAid()) == 0) {
            yoshi.like();
            face = LOVES;
        } else {
            yoshi.hate();
            face = HATES;
        }
    }
    updateFunction = &VersusLovesMe::updateGameEnd;
}

void VersusLovesMe::updateResult()
{
    if (timer > 0) {
        timer--;
        if (timer == 0) {
            if (hasMoreRounds()) {
                firstPlayer = getSharedRandomBelow(Net::connectedConsoleCount);
                startEndSequence(VersusEndSequence::FADE_TO_NEXT_ROUND);
                return;
            }
            showsRound = false;
            updateFunction = &VersusLovesMe::startGameEnd;
        }
    }
    updatePetals();
}

void VersusLovesMe::startResult()
{
    timer = 120;
    playing = false;
    showsResult = true;
    updateFunction = &VersusLovesMe::updateResult;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (lovesMe) {
            if (player == i) {
                winners[i] = 1;
                VersusScoreboard::addPlayerScore(i, 1);
            } else {
                winners[i] = 0;
            }
        } else {
            if (player == i) {
                winners[i] = 0;
                VersusScoreboard::addPlayerScore(i, -1);
            } else {
                winners[i] = 1;
            }
        }
    }
}

inline bool VersusLovesMe::isPetalTouched(s32 index)
{
    return petals[index].position.sub(touch).length() < TOUCH_DISTANCE;
}

inline void VersusLovesMe::holdPetal(s32 index)
{
    Petal& petal = petals[index];
    petal.held = true;
    petal.velocity.x = 0;
    petal.velocity.y = 0;
    heldPetal = index;
    petal.grip.x = touch.x;
    petal.grip.y = touch.y;
}

inline void VersusLovesMe::countPetal()
{
    petalsLeft--;
    pickCount++;
    if (petalsLeft > 0) {
        if (pickCount == 1) {
            if (player == Net::localAid)
                canPass = true;
        } else if (pickCount >= MOST_PICKS) {
            canPass = false;
            turnTimer = 30;
        }
    } else {
        Sound::lowerMusic();
        canPass = false;
    }

    if (lovesMe) {
        lovesMe = false;
        if (petalsLeft >= 1) {
            showAnswer(Banner::LOVES_ME_NOT);
            face = LOVES_NOT;
            if (answer >= 0) {
                lovesMeNotAnimation.restart();
                lovesMeNotAnimation.playing = true;
            }
            answer = LOVES_ME_NOT;
            Sound::playGameSFX(Sound::SFX_MGH_HANA_REL_KIRAI);
        }
    } else {
        lovesMe = true;
        if (petalsLeft >= 1) {
            showAnswer(Banner::LOVES_ME);
            face = LOVES_A_LITTLE;
            Sound::playGameSFX(Sound::SFX_MGH_HANA_REL_SUKI);
            lovesMeAnimation.restart();
            lovesMeAnimation.playing = true;
            answer = LOVES_ME;
        }
    }
    faceTimer = FACE_FRAMES;
}

void VersusLovesMe::updateTurn()
{
    if (turnTimer > 0) {
        turnTimer--;
        if (turnTimer <= 0)
            updateFunction = &VersusLovesMe::startTurn;
        updatePetals();
        return;
    }

    lastTouch.x = touch.x;
    lastTouch.y = touch.y;
    if (Touch::consoles[player].down) {
        touch.x = Touch::consoles[player].x << 12;
        touch.y = Touch::consoles[player].y << 12;
    }
    if (heldPetal < 0) {
        if (isPassTouched()) {
            Sound::playGameSFX(Sound::SFX_VS_PLAYER_PASS);
            updateFunction = &VersusLovesMe::startTurn;
        } else if (Touch::isPressed(Touch::consoles[player])) {
            for (s32 i = 0; i < PETAL_COUNT; i++) {
                if (petals[i].exists && petals[i].held != true && petals[i].picked != true && isPetalTouched(i)) {
                    Sound::playGameSFX(Sound::SFX_MGH_HANA_CHIGIRU);
                    holdPetal(i);
                    showAnswer(-1);
                    face = WAITS;
                    lovesMeAnimation.restart();
                    lovesMeNotAnimation.restart();
                    break;
                }
            }
            if (heldPetal < 0) {        // one of this player's that falls down
                for (s32 i = 0; i < PETAL_COUNT; i++) {
                    if (petals[i].exists && petals[i].held != true && player == petals[i].player && isPetalTouched(i)) {
                        holdPetal(i);
                        break;
                    }
                }
            }
        }
    } else {
        bool newPetal = false;
        if (Touch::consoles[player].down) {
            Vec2 distance = touch.sub(lastTouch);
            petals[heldPetal].position.x += distance.x;
            petals[heldPetal].position.y += distance.y;
        } else {
            if (!petals[heldPetal].picked) {
                petals[heldPetal].picked = true;
                if (!petals[heldPetal].counted) {
                    newPetal = true;
                    petals[heldPetal].counted = true;
                    yoshi.pickPetal();
                }
            }
            petals[heldPetal].held = false;
            heldPetal = -1;
        }
        if (newPetal)
            countPetal();
    }

    if (petalsLeft <= 0 && petalsGone) {
        if (timer > 0) {
            timer--;
            if (timer <= 0)
                updateFunction = &VersusLovesMe::startResult;
        } else {
            removeBanners(Banner::ALL_KINDS);
            banner = -1;
            if (lovesMe) {
                face = LOVES;
                showAnswer(Banner::REALLY_LOVES_ME);
                Sound::playGameSFX(Sound::SFX_MGH_HANA_SUKI);
                unk2430 = 2;
            } else {
                face = HATES;
                showAnswer(Banner::REALLY_LOVES_ME_NOT);
                Sound::playGameSFX(Sound::SFX_MGH_HANA_KIRAI2);
                unk2430 = 3;
            }
            timer = 60;
        }
    }
    updatePetals();
}

void VersusLovesMe::startTurn()
{
    if (pickCount > 0)
        canPass = false;
    pickCount = 0;
    if (player >= 0)
        removeBanners(Banner::TURN + player);
    if (player < 0)
        player = firstPlayer;
    else
        player++;
    if (player >= Net::connectedConsoleCount)
        player = 0;
    showBanner(Banner::TURN + player, 128, 184, ON_LOWER, OWN_PRIORITY, Banner::FROM_RIGHT);
    playing = true;
    updateFunction = &VersusLovesMe::updateTurn;
}

void VersusLovesMe::updateStarterChoice()
{
    if (starterRoulette.isDone())
        updateFunction = &VersusLovesMe::startTurn;
}

void VersusLovesMe::updateRoundStart()
{
    roundCount++;
    updateFunction = &VersusLovesMe::updateStarterChoice;
}

bool VersusLovesMe::isPassTouched()
{
    if (petalsLeft <= 0 || pickCount <= 0 || pickCount >= MOST_PICKS || !Touch::isPressed(Touch::consoles[player]))
        return false;
    s32 x = Touch::consoles[player].x;
    s32 y = Touch::consoles[player].y;
    if (App::region == 'J')
        return x >= 0 && x <= 48 && y >= 80 && y <= 111;
    return x >= 0 && x <= 70 && y >= 144 && y <= 176;
}

void VersusLovesMe::showAnswer(s32 kind)
{
    if (banner >= 0)
        removeBanners(banner);
    banner = kind;
    if (banner >= 0)
        showBanner(banner, 128, 24, ON_LOWER, OWN_PRIORITY, Banner::USUAL_MOTION);
}

void VersusLovesMe::updatePetals()
{
    petalsGone = true;
    for (s32 i = 0; i < PETAL_COUNT; i++) {
        Petal& petal = petals[i];
        if (!petal.exists)
            continue;
        if (petal.held == true) {
            petalsGone = false;
        } else if (!petal.picked) {
            petalsGone = false;
        } else if (i != heldPetal) {
            petal.velocity.y += GRAVITY;
            if (petal.velocity.y >= MAX_FALL_SPEED)
                petal.velocity.y = MAX_FALL_SPEED;
            petal.position.x += petal.velocity.x;
            petal.position.y += petal.velocity.y;
            if (petal.position.y >= FX32(256))
                petal.exists = false;
            else
                petalsGone = false;
        }
    }
}

void VersusLovesMe::restart(s32 step)
{
    if (step == VersusEndSequence::NONE) {
        roundCount = 0;
        round = 0;
        showsRound = true;
    } else {
        showAnswer(-1);
        yoshi.reset();
        round++;
    }
    starterRoulette.start(firstPlayer);

    lovesMeAnimation.start(&lovesMeData, BOTTOM_SCREEN, 1, true, true);
    lovesMeAnimation.playing = false;
    lovesMeAnimation.screenGap = getScreenGap();
    lovesMeNotAnimation.start(&lovesMeNotData, BOTTOM_SCREEN, 1, true, true);
    lovesMeNotAnimation.playing = false;
    lovesMeNotAnimation.screenGap = getScreenGap();
    lovesMeAnimation.setFrame(3);       // does nothing: there are only three
    answer = NO_ANSWER;

    touch.x = 0;
    touch.y = 0;
    lastTouch.x = touch.x;
    lastTouch.y = touch.y;
    setScreenGap(32);
    for (s32 i = 0; i < PETAL_COUNT; i++) {
        petals[i].exists = false;
        petals[i].held = false;
        petals[i].picked = false;
        petals[i].counted = false;
        petals[i].player = -1;
        petals[i].position.x = 0;
        petals[i].position.y = 0;
        petals[i].grip.x = 0;
        petals[i].grip.y = 0;
        petals[i].velocity.x = 0;
        petals[i].velocity.y = 0;
    }

    // In a circle around the middle, in any order: the later ones are above the others.
    petalsLeft = getSharedRandomBelow(MAX_PETALS - MIN_PETALS + 1) + MIN_PETALS;
    u32 angle = getSharedRandomBelow(0x10000);
    for (s32 i = 0; i < petalsLeft; i++) {
        petals[i].angle = angle + i * 0x10000 / petalsLeft;
        petals[i].position.x = 0;
        petals[i].position.y = FX32(48);
        petals[i].position.applyRot(petals[i].angle);
        petals[i].position.x += FX32(128);
        petals[i].position.y += FX32(96);
        petals[i].exists = true;
    }
    for (s32 i = 0; i < petalsLeft; i++) {
        s32 other = getSharedRandomBelow(petalsLeft);
        if (other == i)
            continue;
        s16 petalAngle = petals[i].angle;
        petals[i].angle = petals[other].angle;
        petals[other].angle = petalAngle;
        fx32 x = petals[i].position.x;
        fx32 y = petals[i].position.y;
        petals[i].position.x = petals[other].position.x;
        petals[i].position.y = petals[other].position.y;
        petals[other].position.x = x;
        petals[other].position.y = y;
    }

    player = -1;
    heldPetal = -1;
    lovesMe = false;
    updateFunction = &VersusLovesMe::updateRoundStart;
    faceTimer = 0;
    timer = 0;
    face = WAITS;
    petalsGone = false;
    backgroundAngle = 0;
    G2_BlendNone();
    G2S_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG3, 6, 10);
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        unk2444[i] = 0;
        winners[i] = 0;
    }
    banner = -1;
    pickCount = 0;
    unk2430 = 0;
    canPass = false;
    playing = false;
    showsResult = false;
    turnTimer = 0;
}

s32 VersusLovesMe::onRender()
{
    starterRoulette.draw();
    scoreboard.draw();
    if (showsRound)
        drawRound(round, 222, 60, ON_BOTH, 1);
    if (playing) {
        if (player == Net::localAid) {
            bool japanese = App::region == 'J';
            drawPictureOnBoth(passPictures[canPass ? 0 : 1], japanese ? 24 : 38, japanese ? 96 : 160, OWN_PALETTE, 1);
        }
        drawPictureOnBoth(pickCountPictures[pickCount], 24, 64, OWN_PALETTE, 1);
    }
    if (showsResult) {
        drawPlayerName(player, 128, 144, ON_BOTH, OWN_PRIORITY);
        if (lovesMe) {
            drawSpriteOnLower(pictures[RED_PLUS + player], 120, 160, NULL);
            drawNumber(136, 160, 1, ON_LOWER, 0, RIGHT_ALIGNED, getPlayerDigits(player));
        } else {
            drawSpriteOnLower(pictures[RED_MINUS + player], 120, 160, NULL);
            drawNumber(136, 160, 1, ON_LOWER, 0, RIGHT_ALIGNED, getPlayerDigits(player));
        }
    }

    // The lower screen's two backgrounds move against each other, by a pixel.
    backgroundAngle += 0xC0;
    s32 offset = (FX_SinIdx(backgroundAngle) + 0x80) / 0x100;
    setSubBG2Offset(offset, offset + 8);
    offset = (0x80 - FX_SinIdx(backgroundAngle)) / 0x100;
    setSubBG3Offset(offset, offset);

    drawPictureOnBoth(facePictures[face], 128, 96, OWN_PALETTE, 1);
    for (s32 i = 0; i < PETAL_COUNT; i++) {
        Petal& petal = petals[i];
        if (!petal.exists)
            continue;
        s32 priority = heldPetal == i ? 0 : 1;
        SpriteAnimation& animation = answer == LOVES_ME ? lovesMeAnimation : lovesMeNotAnimation;
        animation.doubleSize = false;
        animation.priority = priority;
        animation.rotation = petal.angle + 0x8000;
        animation.draw(petal.position.x >> 12, petal.position.y >> 12);
    }
    FlowerYoshi::setupCamera(&camera);
    yoshi.draw();
    return 1;
}

s32 VersusLovesMe::onUpdate()
{
    scoreboard.update();
    starterRoulette.update();
    lovesMeAnimation.update();
    lovesMeNotAnimation.update();
    if (faceTimer > 0) {
        if (heldPetal == -1) {
            faceTimer--;
            if (faceTimer <= 0 && petalsLeft >= 1) {
                face = WAITS;
                lovesMeAnimation.restart();
                lovesMeNotAnimation.restart();
            }
        } else {
            faceTimer = FACE_FRAMES;
        }
    }
    if (isSet(updateFunction))
        (this->*updateFunction)();
    yoshi.update();
    return 1;
}

s32 VersusLovesMe::onCreate()
{
    Game::setFrameLength(1);
    G2_SetBG2Control(GX_BGCNT(0, 0, 20, 5, 0));
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(3);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 20, 5, 0));
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(3);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 20, 5, 0));
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(3);
    loadGraphics(FILE_UPPER_TILES, G2_GetBG2CharPtr);
    loadGraphics(FILE_LOWER_TILES, G2S_GetBG2CharPtr);
    loadGraphics(FILE_UPPER_SCREEN, G2_GetBG2ScrPtr);
    void* screen = FS::loadExtFile(FILE_LOWER_SCREEN);
    MI_UncompressLZ16(screen, G2S_GetBG2ScrPtr());
    MI_UncompressLZ16(screen, G2S_GetBG3ScrPtr());
    FS::unloadFile(screen);
    loadPaletteFlushed(FILE_UPPER_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadPaletteFlushed(FILE_LOWER_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    G2_BlendNone();
    G2S_SetBlendAlpha(GX_PLANE_BG2, GX_PLANE_BG3, 6, 10);
    visiblePlanes |= GX_PLANE_BG2;
    visiblePlanesSub |= GX_PLANE_BG2 | GX_PLANE_BG3;
    loadGameSprites(FILE_SPRITE_TILES, FILE_SPRITE_PALETTE);

    scoreboard.setup();
    scoreboard.setNameY(FX32(160), ON_UPPER, ALL_PLAYERS);
    scoreboard.setScoreY(FX32(176), ON_UPPER, ALL_PLAYERS);
    scoreboard.negativeScores = true;
    scoreboard.resetScores();
    restart(VersusEndSequence::NONE);
    visiblePlanes |= GX_PLANE_BG0;
    G2_SetBG0Priority(1);
    yoshi.create();
    FlowerYoshi::setupCamera(&camera);
    VersusEndSequence::winnersX = 128;
    VersusEndSequence::winnersY = 160;
    return 1;
}

Object* VersusLovesMe::create()
{
    return new VersusLovesMe;
}

}
