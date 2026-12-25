#include "Game/BuildTime.hpp"
#include "System/FS.hpp"

char BuildTime::text[32];

extern const char buildTimePath[];
const char buildTimePath[] = "/BUILDTIME";

void BuildTime::load()
{
    FS::loadFile(buildTimePath, text, sizeof(text));
}

void BuildTime::onStartup()
{
}
