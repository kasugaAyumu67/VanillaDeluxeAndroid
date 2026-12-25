#include "Game/StageController.hpp"

bool StageController::held;

StageController::~StageController()
{
}

bool StageController::preUpdate()
{
    if (!Actor::preUpdate())
        return false;
    return !held || runsWhenHeld;
}

StageController::StageController()
{
    actorType = ACTOR_STAGE_ACTOR;
    actorCategory = ACTOR_CATEGORY(actorType);
    actorCategory |= ACTOR_CATEGORY_CONTROLLERS;
}
