// ov128
#include "Minigame/Games/PicturePoker.hpp"
#include "Math/Math.hpp"
#include "Minigame/Banner.hpp"
#include "Minigame/CoinBet.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Files.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_HAND_VALUE_TILES 0xCD08            // the table of the hands and what they pay, on the upper screen
#define FILE_HAND_VALUE_PALETTE 0xCD09
#define PANEL_TILES (GX_VRAM_OBJ + 0x3000)      // one color: the dark area behind the table

#define CARDS_PER_PICTURE 5
#define HAND_X 44
#define HAND_Y 128
#define LUIGI_HAND_Y 16
#define CARD_SPACING 40

#define BUTTON_X 128
#define BUTTON_Y 88
#define BUTTON_WIDTH 72                         // half of it, like the height
#define BUTTON_HEIGHT 20

s32 PicturePoker::exchanging;
s32 PicturePoker::unk02105C18;
s32 PicturePoker::decided;
s32 PicturePoker::exchangesLeft = 1;

static u32 picturePokerArchives[] = {
    FS::Archive::ARCHIVE_CARD, FS::Archive::ARCHIVE_MG_LUIGI_MODEL, FS::Archive::ARCHIVE_END
};

GameProfile picturePokerProfile = {
    PicturePoker::create, SCENE_PICTURE_POKER, SCENE_PICTURE_POKER, GameScene::MUSIC_GOES_ON, Sound::BGM_CASINO,
    picturePokerArchives
};

static const s32 handPays[PicturePoker::RANK_COUNT] = { 0, 2, 3, 4, 6, 8, 16 };         // times the bet

PicturePoker::~PicturePoker()
{
}

s32 PicturePoker::onDestroy()
{
    exchanging = false;
    decided = false;
    unk02105C18 = 0;
    return 1;
}

s32 PicturePoker::onRender()
{
    CasinoLuigi::setupCamera(&camera);
    if (step > WAIT_FOR_CARDS && step < LEAVE) {
        // The line of the hand that has won blinks.
        s32 hiddenLine = -1;
        if (step > END_BANNER && frames & 8 && Card::compare(cards, luigiCards) == 1)
            hiddenLine = FIVE_OF_A_KIND - Card::rate(cards, NULL);
        for (s32 i = 0; i < FIVE_OF_A_KIND; i++) {
            if (i != hiddenLine)
                drawPictureOnUpper(handValuePictures[i], 40, 12 + i * 16, OWN_PALETTE, OWN_PRIORITY);
        }
        drawPictureOnUpper(handValuePanelPicture, 40, 56, OWN_PALETTE, OWN_PRIORITY);
    }
    drawCoins(12, 12, ON_LOWER);
    drawStars();
    if (mostStarsNow < stars)
        mostStarsNow = stars;
    setPoints(mostStarsNow);
    CoinBet::draw();
    drawPictureList();
    for (s32 i = HAND_SIZE - 1; i >= 0; i--) {
        if ((pictures[0] != cards[i].picture && pictures[1] != cards[i].picture) || frames & 8)
            cards[i].draw();
    }
    for (s32 i = HAND_SIZE - 1; i >= 0; i--) {
        if ((luigiPictures[0] != luigiCards[i].picture && luigiPictures[1] != luigiCards[i].picture) || frames & 8)
            luigiCards[i].draw();
    }
    luigi.draw();
    return 1;
}

s32 PicturePoker::onUpdate()
{
    frames++;
    luigi.update();
    updateGame();
    CoinBet::update();
    return 1;
}

// Luigi deals new cards for those that are gone.
inline void PicturePoker::exchange(Card* cards)
{
    if (luigi.isWaiting()) {
        s32 count = Card::count(cards, Card::GONE);
        if (count != 0) {
            dealtCards = 0;
            luigi.unk2EA = 0;
            luigi.deal(count, &dealtCards);
        }
    } else {
        s32 i = Card::find(cards, Card::GONE);
        if (i > -1 && dealtCards != 0) {
            cards[i].state = Card::REPLACED;
            dealtCards--;
        }
    }
}

inline s32 PicturePoker::getPay(s32 rank)
{
    return handPays[rank] * CoinBet::bet;
}

inline void PicturePoker::compareHands()
{
    s32 luigiRank = Card::rate(luigiCards, luigiPictures);
    s32 rank = Card::rate(cards, pictures);
    if (decided) {
        showBanner(Banner::JUNK + luigiRank, 128, 72, ON_LOWER, OWN_PRIORITY, Banner::FROM_ABOVE);
        showBanner(Banner::JUNK + rank, 128, 120, ON_LOWER, OWN_PRIORITY, Banner::FROM_BELOW);
        if (luigiRank != rank) {
            luigiPictures[0] = PICTURE_COUNT;
            luigiPictures[1] = PICTURE_COUNT;
            pictures[0] = PICTURE_COUNT;
            pictures[1] = PICTURE_COUNT;
        } else if (luigiPictures[0] != pictures[0]) {
            luigiPictures[1] = PICTURE_COUNT;
            pictures[1] = PICTURE_COUNT;
        }
    }

    // Saved already here, before the coins move.
    s32 result = Card::compare(cards, luigiCards);
    if (result == -1) {
        saveCoins(getCoins(), getStars() - 1);
        timer = 90;
    } else if (result == 1) {
        saveCoins(getCoins() + getPay(rank), getStars() + 1);
        timer = 30;
    } else {
        saveCoins(getCoins() + CoinBet::bet, getStars() + 1);
        timer = 90;
    }
}

inline void PicturePoker::finishGame()
{
    s32 result = Card::compare(cards, luigiCards);
    if (result == -1) {
        luigi.lose();
        removeStar();
        startEndSequence(EndSequence::LOSE);
    } else if (result == 1) {
        luigi.win();
        addStar();
        setPoints(stars);
        startEndSequence(EndSequence::WIN);
    } else {
        startEndSequence(EndSequence::DRAW);
        Sound::playGameSFX(Sound::SFX_MGM_L_DRAW);
        Sound::playGameSFX(Sound::SFX_MGM_CASINO_DRAW);
    }
    hidePauseHint();
}

void PicturePoker::updateGame()
{
    switch (step) {
    case SHUFFLE:
        showPauseHint();
        if (luigi.isDealing())
            step++;
        break;
    case DEAL:
        if (luigi.isWaiting()) {
            timer = 16;
            step++;
        } else if (dealtCards > 0) {
            if (cards[dealtCards - 1].state == Card::NONE) {
                cards[dealtCards - 1].state = Card::DEALT;
                luigiCards[dealtCards - 1].state = Card::DEALT;
            }
        }
        break;
    case WAIT_FOR_CARDS:
        timer--;
        if (timer == 0)
            step++;
        break;
    case CHOOSE: {
        const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
        if (!Touch::isPressed(touch) || !Card::areAllTurned(cards) || decided)
            break;
        s32 x = touch.x;
        s32 y = touch.y;
        bool holds = Card::areAll(cards, Card::DOWN);
        if (MATH_ABS(x - BUTTON_X) >= BUTTON_WIDTH || MATH_ABS(y - BUTTON_Y) >= BUTTON_HEIGHT)
            break;
        exchanging = true;
        decided = true;
        step++;
        CoinBet::locked = true;
        Sound::playGameSFX(Sound::SFX_MGM_C_CHANGE);
        saveCoins(getCoins(), getStars());
        if (!holds) {
            s32 count = 0;
            for (s32 i = 0; i < HAND_SIZE; i++) {
                if (cards[i].state == Card::CHOSEN)
                    count++;
            }
            Sound::playGameSFX(count < 2 ? Sound::SFX_MGM_C_TURN_ONLY : Sound::SFX_MGM_C_TURN_ALL1);
        }
        break;
    }
    case EXCHANGE:
        if (decided && Card::areAll(cards, Card::DOWN) && luigi.isWaiting())
            step++;
        else
            exchange(cards);
        break;
    case LUIGI_THROWS:
        Card::throwSingles(luigiCards);
        step++;
        break;
    case LUIGI_EXCHANGES:
        if (Card::areAll(luigiCards, Card::DEALT) && luigi.isWaiting()) {
            if (exchangesLeft-- == 1) {
                step++;
            } else {
                step = CHOOSE;
                exchanging = false;
                decided = false;
                unk02105C18 = 0;
            }
        } else {
            exchange(luigiCards);
        }
        break;
    case START_SORT:
        hidePauseHint();
        for (s32 i = 0; i < HAND_SIZE; i++)
            luigiCards[i].state = Card::DOWN;
        step++;
        break;
    case SORT: {
        bool moving = Card::sort(cards);
        bool luigiMoving = Card::sort(luigiCards);
        if (moving || luigiMoving)
            Sound::playGameSFX(Sound::SFX_MGM_C_SORT);
        step++;
        break;
    }
    case WAIT_FOR_SORTED:
        if (Card::areAll(cards, Card::SORTED) && Card::areAll(luigiCards, Card::SORTED)) {
            timer = 20;
            step++;
        }
        break;
    case SHOW:
        timer--;
        if (timer != 0)
            break;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            cards[i].faceUp = true;
            luigiCards[i].faceUp = true;
        }
        Card::show(cards);
        Card::show(luigiCards);
        Sound::playGameSFX(Sound::SFX_MGM_C_TURN_POKER);
        timer = 60;
        step++;
        break;
    case RATE:
        timer--;
        if (timer == 0) {
            compareHands();
            step++;
        }
        break;
    case START_END:
        timer--;
        if (timer == 0) {
            finishGame();
            timer = 0;
            step++;
        }
        break;
    }

    for (s32 i = 0; i < HAND_SIZE; i++) {
        cards[i].update();
        luigiCards[i].update();
    }
    exchanging = false;
}

void PicturePoker::onShuffle()
{
    s32 ante;
    if (stars < 5)
        ante = 1;
    else if (stars < 10)
        ante = 2;
    else if (stars < 15)
        ante = 3;
    else
        ante = 4;
    CoinBet::start(ante);
}

bool PicturePoker::isEndingDone(s32 endStep)
{
    s32 result;
    switch (step) {
    case END_BANNER:
        result = Card::compare(cards, luigiCards);
        if (result == -1)
            removeBanners(Banner::TOO_BAD);
        else if (result == 1)
            removeBanners(Banner::YOU_WIN);
        timer = 0;
        step++;
        break;
    case PAY:
        if (!luigi.isWaiting())
            break;
        result = Card::compare(cards, luigiCards);
        if (result == -1) {
            CoinBet::loseBet();
            timer = 0;
        } else if (result == 1) {
            CoinBet::win(getPay(Card::rate(cards, NULL)));
            timer = 0;
        } else {
            CoinBet::returnBet();
            timer = 30;
        }
        step++;
        break;
    case WAIT_FOR_COINS:
        if (CoinBet::state == CoinBet::DONE) {
            result = Card::compare(cards, luigiCards);
            Card::rate(cards, NULL);            // not used
            if (result != -1)
                return true;
            step++;
        } else if (Math::step<s16>(timer, 0, 1)) {
            removeBanners(Banner::ALL_KINDS);
        }
        break;
    case LEAVE:
        if (getCoins() != 0)
            return true;
        for (s32 i = 0; i < HAND_SIZE; i++) {
            cards[i].leave();
            luigiCards[i].leave();
        }
        timer = 60;
        step++;
        break;
    case WAIT_FOR_LEAVING:
        if (Math::step<s16>(timer, 0, 1))
            return true;
        break;
    }
    return false;
}

void PicturePoker::restart(s32 endStep)
{
    dealtCards = 0;
    pictures[0] = PICTURE_COUNT;
    pictures[1] = PICTURE_COUNT;
    luigiPictures[0] = PICTURE_COUNT;
    luigiPictures[1] = PICTURE_COUNT;
    luigi.shuffle(4, HAND_SIZE, &dealtCards);
    luigi.unk2EA = 1;
    luigi.afterDeal = CasinoLuigi::INVITE_2;
    Card::resetDeck(CARDS_PER_PICTURE);
    for (s32 i = 0; i < HAND_SIZE; i++) {
        cards[i].reset();
        luigiCards[i].reset();
    }
    CoinBet::reset();
    CoinBet::showsChange = true;
    exchanging = false;
    decided = false;
    unk02105C18 = 0;
    unk33DE = 0;
    exchangesLeft = 1;
    step = SHUFFLE;
}

s32 PicturePoker::onCreate()
{
    setScreenGap(32);
    loadCasinoBackground();
    visiblePlanes = GX_PLANE_BG0 | GX_PLANE_OBJ;
    visiblePlanesSub = GX_PLANE_BG3 | GX_PLANE_OBJ;
    void* upperTiles = FS::loadExtFile(FILE_HAND_VALUE_TILES);
    void* upperPalette = FS::loadExtFile(FILE_HAND_VALUE_PALETTE);
    void* tiles = FS::loadExtFile(FILE_CARD_TILES);
    void* palette = FS::loadExtFile(FILE_CARD_PALETTE);
    MI_UncompressLZ16(upperTiles, (void*)GX_VRAM_OBJ);
    MIi_CpuClear16(0, (void*)PANEL_TILES, 0x1000);
    GX_LoadOBJPltt(upperPalette, 0, 0x20);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(upperTiles);
    FS::unloadFile(upperPalette);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    G2_SetBlendAlpha(GX_PLANE_NONE, GX_PLANE_BG0, 16, 8);
    G2S_BlendNone();
    GXOamAttr* sprite = handValuePanelPicture;
    u16 end;
    do {
        sprite->mode = GX_OAM_MODE_XLU;
        sprite->palette = 0;
        end = sprite->attr3;
        sprite++;
    } while (end != PICTURE_END);

    G2_SetBG0Priority(1);
    CasinoLuigi::setupCamera(&camera);
    if (!luigi.create())
        return 0;
    for (s32 i = 0; i < HAND_SIZE; i++) {
        Vec2 home(FX32(HAND_X + i * CARD_SPACING), FX32(HAND_Y));
        cards[i].setup(home);
        home.y = FX32(LUIGI_HAND_Y);
        luigiCards[i].setup(home);
    }
    step = SETUP;
    timer = 0;
    coins = getSavedCoins();
    shownCoins = coins;
    setStars(getSavedStars());
    mostStarsNow = 0;
    EndSequence::moveTextsUp();
    restart(EndSequence::NONE);
    return 1;
}

Object* PicturePoker::create()
{
    return new PicturePoker;
}

}
