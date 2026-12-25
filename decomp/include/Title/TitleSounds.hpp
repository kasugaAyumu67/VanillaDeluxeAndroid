#pragma once

// The sound effects of the title screen, SAR_OPENING_DEMO in the sound archive.
enum TitleSound {
    SFX_TITLE_YES = 0xF5,
    SFX_TITLE_MARIO_UN_1,               // each of these voices for Mario and for Luigi
    SFX_TITLE_LUIGI_UN_1,
    SFX_TITLE_MARIO_UN_2,
    SFX_TITLE_LUIGI_UN_2,
    SFX_TITLE_MARIO_AWAWA_1,
    SFX_TITLE_LUIGI_AWAWA_1,
    SFX_TITLE_MARIO_AWAWA_2,
    SFX_TITLE_LUIGI_AWAWA_2,
    SFX_TITLE_AWAWA_3,
    SFX_TITLE_HOEE,
    SFX_LUIGI_DECIDE,
    SFX_TITLE_WARBLE,                   // birds
    SFX_TITLE_THUNDER,
    SFX_TITLE_BABEL,
    SFX_TITLE_BOWSER_JR_STEP,
    SFX_TITLE_CLOUD_COMES,
    SFX_TITLE_STEP,
    SFX_TITLE_JUMP,
    SFX_TITLE_BRAKE,
    SFX_TITLE_HIT,
    SFX_TITLE_PEACH_CRY,
    SFX_TITLE_PEACH_HELP,
    SFX_TITLE_PEACH_OH,
    SFX_TITLE_NEW_FALL,                 // the word on the logo
    SFX_TITLE_NEW_SET,
    SFX_TITLE_LOGO_FALL_L,
    SFX_TITLE_LOGO_FALL_S,
    SFX_FILE_SELECTED,
    SFX_FILE_COPYING,
    SFX_FILE_COPY_END,
    SFX_FILE_DELETING,
    SFX_FILE_DELETE_END
};

enum TitleMusic {
    BGM_OPENING_DEMO_1 = 0x6D,
    BGM_OPENING_DEMO_2                  // from the moment Bowser Jr. comes
};
