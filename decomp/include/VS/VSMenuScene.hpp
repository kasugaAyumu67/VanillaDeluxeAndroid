#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Graphics/MenuText.hpp"
#include "Graphics/UI.hpp"
#include "Math/Vec.hpp"

// The menus of Mario vs. Luigi between two games: a page with the settings, then one with the courses. The parent
// console's player chooses for both. A page falls down on the lower screen and leaves to the top again.
class VSMenuScene : public Scene {
public:
    typedef void (VSMenuScene::*Function)();

    enum State {
        FADING_IN,
        AWAITING_OTHER,             // the other console
        SETTINGS_ARRIVED,
        SETTINGS,
        SETTINGS_CHOSEN,
        COURSES_SETUP,
        COURSES,
        COURSE_CHOSEN,              // or the way back to the settings
        FADING_OUT,
        STARTING_STAGE,
        UNUSED_STATE,
        SETTINGS_ENTERING,
        SETTINGS_RECOILING,         // a little way up before they fall
        SETTINGS_LEAVING,
        COURSES_ENTERING,
        COURSES_RECOILING,
        COURSES_LEAVING,
        OK_GOES_DOWN,
        OK_COMES_UP,
        COURSES_ARRIVED,
        STATE_COUNT
    };

    enum Row {                      // of the settings
        ROW_WINS,
        ROW_STARS,
        ROW_LIVES,
        ROW_COURSE,
        ROW_OK
    };

    enum { CHOICE_COUNT = 3 };      // of each of the first three rows
    enum { LIVES_ENDLESS = 2 };     // livesOption
    enum CourseMode { COURSE_RANDOM, COURSE_CHOSEN_EACH_TIME };
    enum { COURSE_COUNT = 5 };
    enum { MOST_WINS = 3 };

    u8 state;                       // State
    u8 row;                         // Row
    s8 timer;                       // frames that a choice is shown for
    u8 unk67;
    bool goesBack;                  // from the courses to the settings
    u32 unk6C;
    BNCL::Object* layout;           // of the page; nothing reads it
    MenuText text;                  // on the upper screen
    void* frameScreen;              // BG1's map with the settings' OK button
    u32 frameScreenSize;
    Vec2 page;                      // how far it is scrolled: it is there at 0
    Vec2 frame;                     // BG1's: the OK button, or the frame around a course
    s16 frameTimer;                 // counts down to 0

    VSMenuScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~VSMenuScene();

    void updateFadingIn();
    void updateAwaitingOther();
    void updateSettingsArrived();
    void updateSettings();
    void updateSettingsChosen();
    void updateCoursesSetup();
    void updateCourses();
    void updateCourseChosen();
    void updateFadingOut();
    void updateStartingStage();
    void updateSettingsEntering();
    void updateSettingsRecoiling();
    void updateSettingsLeaving();
    void updateCoursesEntering();
    void updateCoursesRecoiling();
    void updateCoursesLeaving();
    void updateOKGoesDown();
    void updateOKComesUp();
    void updateCoursesArrived();

    void renderFadingIn();
    void renderAwaitingOther();
    void renderSettingsArrived();
    void renderSettings();
    void renderSettingsChosen();
    void renderCoursesSetup();
    void renderCourses();
    void renderCourseChosen();
    void renderFadingOut();
    void renderStartingStage();
    void renderSettingsEntering();
    void renderSettingsRecoiling();
    void renderSettingsLeaving();
    void renderCoursesEntering();
    void renderCoursesRecoiling();
    void renderCoursesLeaving();
    void renderOKGoesDown();
    void renderOKComesUp();
    void renderCoursesArrived();

    void placeCourseFrame();
    void playCourse();
    void slidePageIn();
    void moveFrameWithPage();
    void loadLayout();              // of the page that comes
    void loadScreens();

    static void highlightCourse();  // the colors of the frame around it
    static void drawWins();         // both players', on the page with the courses
    static void loadPalettes();
    static void loadTiles();

    static s32 getWinsNeeded();     // to win it all
    static s32 getCourse();
    static s32 getStarsNeeded();    // to win one game

    static Object* construct();
    static ObjectProfile profile;

    // What was chosen; it stays until the connection ends.
    static u8 gamesPlayed;
    static u8 courseMode;           // CourseMode
    static u8 starsOption;          // 0 to 2, like the next two
    static u8 course;
    static u8 winsOption;
    static u8 playedCourses;        // bits
    static u8 livesOption;
    static u8 wins[2];              // of each player

    static const u8 starCounts[CHOICE_COUNT];
    static const u8 winCounts[CHOICE_COUNT];
    static const u8 courseStages[COURSE_COUNT];         // the number in the group of stages
    static const u16 courseFrameX[COURSE_COUNT];        // pixels
    static const u16 courseFrameY[COURSE_COUNT];
    static const s32 lifeCounts[CHOICE_COUNT];

    // Objects of the layout, and pictures.
    static s32 livesLabelObjects[2];                    // by Character
    static GXOamAttr* livesLabelPictures[2];
    static s32 courseModeObjects[2];
    static GXOamAttr* courseModePictures[2];
    static GXOamAttr* arrowPictures[2];
    static s32 livesObjects[CHOICE_COUNT];
    static GXOamAttr* livesPictures[CHOICE_COUNT];
    static GXOamAttr* winsPictures[CHOICE_COUNT];
    static s32 starsObjects[CHOICE_COUNT];
    static GXOamAttr* starsPictures[CHOICE_COUNT];
    static GXOamAttr* roundPictures[MOST_WINS * 2 - 1];
    static GXOamAttr* coursePictures[COURSE_COUNT];
    static s32 arrowObjects[ROW_OK * 2];                // left and right of each row

    static GXOamAttr marioLivesLabel[];
    static GXOamAttr luigiLivesLabel[];
    static GXOamAttr winsLabel[];
    static GXOamAttr starsLabel[];
    static GXOamAttr courseLabel[];
    static GXOamAttr roundLabel[];
    static GXOamAttr okLabel[];
    static GXOamAttr leftArrow[];
    static GXOamAttr rightArrow[];
    static GXOamAttr backButton[];
    static GXOamAttr randomChoice[];
    static GXOamAttr chooseChoice[];
    static GXOamAttr endlessChoice[];
    static GXOamAttr lives3[];
    static GXOamAttr lives5[];
    static GXOamAttr wins1[];
    static GXOamAttr wins2[];
    static GXOamAttr wins3[];
    static GXOamAttr stars3[];
    static GXOamAttr stars5[];
    static GXOamAttr stars10[];
    static GXOamAttr round1[];
    static GXOamAttr round2[];
    static GXOamAttr round3[];
    static GXOamAttr round4[];
    static GXOamAttr round5[];
    static GXOamAttr fieldPicture[];
    static GXOamAttr basementPicture[];
    static GXOamAttr icePicture[];
    static GXOamAttr pipePicture[];
    static GXOamAttr fortPicture[];
};
CHECK_SIZEOF(VSMenuScene, 0x148);

inline bool isSet(const VSMenuScene::Function& function) { return *(const u32*)&function != 0; }
