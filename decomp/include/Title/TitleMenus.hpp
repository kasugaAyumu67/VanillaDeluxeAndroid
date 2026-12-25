#pragma once

// What the title screen's menus have in common.
#define TITLE_SLIDE_FRAMES 12
#define TITLE_MESSAGE_DISTANCE 64           // pixels
#define TITLE_FILE_DISTANCE 320
#define TITLE_BUTTON_FRAMES 3               // a button's way down, and up again
#define TITLE_WAIT_FRAMES 10                // until something happens then
#define TITLE_WRITING_FRAMES 120            // before the console's memory is written: long enough to read the message

#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA

enum TitleMessage {                         // /script/data.bmg
    MESSAGE_SELECT_FILE,
    MESSAGE_SELECT_SOURCE,                  // "Select a file to copy."
    MESSAGE_SELECT_TARGET,                  // "Select a file to copy to."
    MESSAGE_OVERWRITE,                      // "Is it OK to overwrite this file?"
    MESSAGE_COPYING,
    MESSAGE_COPIED,
    MESSAGE_SELECT_ERASE,                   // "Select a file to erase."
    MESSAGE_ERASE,                          // "Is it OK to erase this file?"
    MESSAGE_ERASING,
    MESSAGE_ERASED
};

enum TitleTouchBox {                        // of the file select's layout
    TOUCH_COPY = 3,                         // after the files
    TOUCH_ERASE,
    TOUCH_YES,
    TOUCH_NO
};

enum TitleError {                           // for the scene that tells it
    ERROR_WRITING_OPTIONS = 15,
    ERROR_ERASING_FILE,
    ERROR_COPYING_FILE
};
