// ov123
#include "Actors/Toadsworth.hpp"
#include "Actors/Timer.hpp"
#include "Actors/ToadHouseBlock.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x570,
    FILE_MODEL = 0x571
};

enum {
    OBJECT_CARD_ITEM = 0x20,
    OBJECT_HAMMER_BRO = 0x44,
    OBJECT_SLEDGE_BRO = 0x46,
    OBJECT_FIRE_BRO = 0x58,
    OBJECT_BOOMERANG_BRO = 0x59,
    OBJECT_SNAILICORN = 0x5B,
    OBJECT_TOAD_HOUSE_BLOCK = 0x108
};

enum { SFX_MAGIC = 0x189, SFX_BLOCKS_SPREAD = 0x18C, SFX_BLOCKS_GATHER = 0x18D };

enum {
    PARTICLE_MAGIC_END_1 = 0,
    PARTICLE_MAGIC_END_2 = 0xD8,
    PARTICLE_MAGIC = 0xD9                   // from the wand
};

enum { NODE_WAND = 8 };

enum {                                      // frames of ANIMATION_MAGIC
    MAGIC_START_FRAME = 49,
    MAGIC_SPAWN_FRAME = 98,
    MAGIC_END_FRAME = 99
};

enum { ALL_CARDS = (1 << Toadsworth::CARD_COUNT) - 1 };

const s32 Toadsworth::cards[CARD_COUNT] = {
    CARD_ONE_UP, CARD_ONE_UP, CARD_ONE_UP, CARD_THREE_UP, CARD_DOUBLE, CARD_BOWSER
};

const Toadsworth::StateFunction Toadsworth::cardIntroFunction = &Toadsworth::cardIntroState;
const Toadsworth::StateFunction Toadsworth::enemiesBeatenFunction = &Toadsworth::enemiesBeatenState;
const Toadsworth::StateFunction Toadsworth::enemiesFunction = &Toadsworth::enemiesState;
const Toadsworth::StateFunction Toadsworth::picturesFunction = &Toadsworth::picturesState;
const Toadsworth::StateFunction Toadsworth::prizeFunction = &Toadsworth::prizeState;
const Toadsworth::StateFunction Toadsworth::prizeIntroFunction = &Toadsworth::prizeIntroState;
const Toadsworth::StateFunction Toadsworth::leaveFunction = &Toadsworth::leaveState;
const Toadsworth::StateFunction Toadsworth::resolveFunction = &Toadsworth::resolveState;
const Toadsworth::StateFunction Toadsworth::cardGameFunction = &Toadsworth::cardGameState;

const ActorProfile Toadsworth::profile = { Toadsworth::construct, 0x86, 0x98, Toadsworth::loadResources };

Toadsworth::~Toadsworth()
{
}

void Toadsworth::postRender3D()
{
    model.getNodePosition(NODE_WAND, wandPosition);
}

s32 Toadsworth::onUpdate()
{
    if (playsSpecialMusic && SND::isBGMStopped()) {
        SND::stopRequestedBGM(BGM_FANFARE_KINO);
        playsSpecialMusic = false;
    }
    updateState();
    return 1;
}

inline void Toadsworth::showModel()
{
    activeSize.x = 32;
    activeSize.y = 32;
    viewOffset.x = 0;
    viewOffset.y = 16;
    renderSize.x = 16;
    renderSize.y = 32;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    collisionType = COLLISION_UNK1;
}

s32 Toadsworth::onCreate()
{
    house = settings & 0xF;
    magicEmitter = 0;
    playsSpecialMusic = false;
    if (house != HOUSE_ENEMIES) {
        if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
            return 0;
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        direction = LEFT;
        rotation.y = 0;
        unk500 = 0;
    }

    if (house == HOUSE_CARDS) {
        threeUpBlock = Net::getRandomBelow(CARD_COUNT);
        doubleBlock = Net::getRandomBelow(CARD_COUNT);
        bowserBlock = Net::getRandomBelow(CARD_COUNT);
        if (threeUpBlock == doubleBlock) {
            doubleBlock++;
            if (doubleBlock >= CARD_COUNT)
                doubleBlock = 0;
        }
        u8 used = 0;
        used |= 1 << threeUpBlock;
        used |= 1 << doubleBlock;
        bowserBlock = getFreeBlock(used);
        doubleCardMoves = false;
        bowserCardMoves = false;
        cardsShown = 0;
        cardsResolved = false;
        switchState(cardIntroFunction);
        showModel();
    } else if (house == HOUSE_ROULETTE || house == HOUSE_ITEM) {
        switchState(prizeIntroFunction);
        showModel();
    } else if (house == HOUSE_PICTURES) {
        unk500 = 1;
        switchState(picturesFunction);
        showModel();
    } else {
        visible = false;
        switchState(enemiesFunction);
    }
    return 1;
}

bool Toadsworth::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool Toadsworth::enemiesBeatenState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 180;
    } else if (updateStep != -1) {
        if (cooldownA == 0) {
            Base::destroy();
            SND::stopBGM(30);
            Stage::exitLevel(Stage::EXIT_MUSHROOM_HOUSE);
        }
    }
    return true;
}

bool Toadsworth::enemiesState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        u32 enemies = getActorCount(OBJECT_HAMMER_BRO);
        enemies += getActorCount(OBJECT_FIRE_BRO);
        enemies += getActorCount(OBJECT_BOOMERANG_BRO);
        enemies += getActorCount(OBJECT_SLEDGE_BRO);
        enemies += getActorCount(OBJECT_SNAILICORN);
        if (enemies == 0)
            switchState(enemiesBeatenFunction);
    }
    return true;
}

bool Toadsworth::picturesState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        model.update();
    return true;
}

bool Toadsworth::prizeState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (unk500 != 0)
            switchState(leaveFunction);
        model.update();
    }
    return true;
}

bool Toadsworth::prizeIntroState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(1), 0);
        introStep = INTRO_WAIT;
        timer = 32;
        spawnStep = SPAWN_NOTHING;
        gameBegins = false;
        Game::getPlayer(0)->beginCutscene(false);
    } else if (updateStep != -1) {
        countDown(timer);
        if (introStep == INTRO_WAIT) {
            if (timer == 0) {
                model.init(ANIMATION_MAGIC, FrameCtrl::ONCE, FX32(1), 0);
                introStep = INTRO_MAGIC;
            }
        } else if (introStep == INTRO_MAGIC) {
            runMagic();
            if (spawnStep == SPAWN_NOTHING && model.getFrame() == MAGIC_SPAWN_FRAME) {
                spawnStep = SPAWN_BEGUN;
                spawnBlock();
                SND::playSFX(SFX_MAGIC, &position);
            }
            if (model.finished() && spawnStep == SPAWN_BEGUN) {
                model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(1), 0);
                introStep = INTRO_SHOWN;
                nextCard = 0;
            }
        } else if (introStep == INTRO_SHOWN) {
            if (gameBegins) {
                Game::getPlayer(0)->endCutscene();
                switchState(prizeFunction);
            }
        }
        model.update();
    }
    return true;
}

bool Toadsworth::leaveState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = 180;
        leaving = false;
        if (house == HOUSE_ROULETTE || house == HOUSE_ITEM)
            Game::getPlayer(Game::localPlayerID)->physicsFlag &= ~PlayerBase::PHYSICS_NO_DOORS;
    } else if (updateStep != -1) {
        if (!leaving) {
            if (getActorCount(OBJECT_CARD_ITEM) != 0) {
                switchState(cardGameFunction);
            } else if (cooldownA == 0) {
                SND::stopBGM(30);
                Stage::exitLevel(Stage::EXIT_LEVEL_BEATEN);
                leaving = true;
            }
        }
        model.update();
    }
    return true;
}

bool Toadsworth::resolveState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = 120;
    } else if (updateStep != -1) {
        countDown(timer);
        if (timer == 0) {
            cardsResolved = true;
            switchState(leaveFunction);
        }
        model.update();
    }
    return true;
}

bool Toadsworth::cardGameState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        u32 others = ~(1 << bowserBlock);
        u32 all = others & ALL_CARDS;
        if (all == (unk500 & others)) {
            if (!gameOver) {
                gameOver = true;
                playsSpecialMusic = true;
                SND::requestSpecialBGM(BGM_FANFARE_KINO);
            }
            if (all == (cardsShown & others))
                switchState(resolveFunction);
            else if (getActorCount(OBJECT_CARD_ITEM) == 0)
                switchState(leaveFunction);
        }
        if (bowserCardMoves) {
            bowserCardMoves = false;
            u8 used = 0;
            used |= 1 << threeUpBlock;
            used |= 1 << doubleBlock;
            used |= 1 << bowserBlock;
            bowserBlock = getFreeBlock(used);
        }
        if (doubleCardMoves) {
            doubleCardMoves = false;
            u8 used = 0;
            used |= 1 << threeUpBlock;
            used |= 1 << doubleBlock;
            used |= 1 << bowserBlock;
            doubleBlock = getFreeBlock(used);
        }
        model.update();
    }
    return true;
}

bool Toadsworth::cardIntroState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(1), 0);
        introStep = INTRO_WAIT;
        nextCard = 0;
        nextHiddenCard = 0;
        cardsHidden = 0;
        timer = 32;
        blocksGather = false;
        spawnStep = SPAWN_NOTHING;
        Game::getPlayer(0)->beginCutscene(false);
    } else if (updateStep != -1) {
        countDown(timer);
        if (introStep == INTRO_WAIT) {
            if (timer == 0) {
                model.init(ANIMATION_MAGIC, FrameCtrl::ONCE, FX32(1), 0);
                introStep = INTRO_MAGIC;
            }
        } else if (introStep == INTRO_MAGIC) {
            runMagic();
            if (spawnStep == SPAWN_NOTHING) {
                if (model.getFrame() == MAGIC_SPAWN_FRAME) {
                    SND::playSFX(SFX_MAGIC, &position);
                    spawnStep = SPAWN_BEGUN;
                    spawnCard();
                    nextCard++;
                    spawnCard();
                    nextCard++;
                }
            } else if (spawnStep == SPAWN_BEGUN) {
                spawnCard();
                nextCard++;
                spawnCard();
                nextCard++;
                if (nextCard >= CARD_COUNT)
                    spawnStep = SPAWN_DONE;
            }
            if (model.finished() && spawnStep == SPAWN_DONE) {
                model.init(ANIMATION_STAND, FrameCtrl::LOOPING, FX32(1), 0);
                introStep = INTRO_SHOWN;
                nextCard = 0;
                timer = 60;
            }
        } else if (introStep == INTRO_SHOWN) {
            if (timer == 0) {
                nextHiddenCard = nextCard + 1;
                timer = 16;
                nextCard++;
                if (nextCard == CARD_COUNT - 1)
                    timer = 32;
                if (nextCard >= CARD_COUNT) {
                    introStep = INTRO_HIDDEN;
                    timer = 32;
                }
            }
        } else if (introStep == INTRO_HIDDEN) {
            if (timer == 0) {
                introStep = INTRO_GATHER;
                SND::playSFX(SFX_BLOCKS_GATHER, &position);
                blocksGather = true;
                timer = 48;
            }
        } else if (introStep == INTRO_GATHER) {
            if (timer == 0) {
                blocksMixed = true;
                introStep = INTRO_MIX;
                timer = 80;
                SND::playSFX(SFX_BLOCKS_SPREAD, &position);
            }
        } else if (introStep == INTRO_MIX) {
            if (timer == 0) {
                Game::getPlayer(0)->endCutscene();
                switchState(cardGameFunction);
                gameBegins = true;
            }
        }
        model.update();
    }
    return true;
}

void Toadsworth::runMagic()
{
    s32 frame = model.frameController.currentFrame >> 12;
    if (frame == MAGIC_END_FRAME) {
        Particle::Handler::createParticle(PARTICLE_MAGIC_END_2, position);
        Particle::Handler::createParticle(PARTICLE_MAGIC_END_1, position);
    }
    if (frame >= MAGIC_START_FRAME && frame <= MAGIC_END_FRAME)
        magicEmitter = Particle::Handler::runEmitter(magicEmitter, PARTICLE_MAGIC, wandPosition, NULL, NULL, NULL, NULL);
}

u8 Toadsworth::getFreeBlock(u8 usedBlocks)
{
    u8 block = Net::getRandomBelow(CARD_COUNT);
    for (s32 i = 0; i < CARD_COUNT; i++) {
        if (!(usedBlocks & 1 << block))
            return block;
        block++;
        if (block >= CARD_COUNT)
            block = 0;
    }
    return block;
}

void Toadsworth::spawnBlock()
{
    Vec3 place = position;
    place.x -= FX32(32);
    place.y += FX32(48);
    s32 kind = house - HOUSE_ROULETTE + ToadHouseBlock::KIND_ROULETTE;
    Actor::spawnActor(OBJECT_TOAD_HOUSE_BLOCK, kind << ToadHouseBlock::SETTING_KIND_SHIFT, &place, NULL, NULL, NULL);
}

void Toadsworth::spawnCard()
{
    Vec3 place = position;
    place.x -= FX32(16);
    place.y += FX32(24);
    Actor::spawnActor(OBJECT_CARD_ITEM, cards[nextCard] | nextCard << CARD_BLOCK_SHIFT | CARD_HIDES, &place, NULL, NULL, NULL);
}

bool Toadsworth::updateState()
{
    if (updateFunction == NULL)
        switchState(cardGameFunction);
    return (this->**updateFunction)();
}

bool Toadsworth::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

bool Toadsworth::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    OAM::loadFilesToVRAM(0x17);
    OAM::loadFilesToVRAM(0x1A);
    OAM::loadFilesToVRAM(0x1B);
    return true;
}

Object* Toadsworth::construct()
{
    return new Toadsworth;
}
