// RetroAchievements (retroachievements.org): what is earned here goes to the player's account, to that site's set for the game
// (game 11729). The site lets ports of a game use its set as it is, in Casual mode, with a User-Agent of their own (since
// 2026-12-06): never a hardcore unlock, and nothing that says it comes from an emulator.
//
// The player logs in on the settings' Achievements page, by hand or from a phone. The password is sent once, for the token
// that the site gives back; only that is kept (user/retroachievements.txt, apart from the settings), and logging out deletes
// it. Without a login nothing is ever sent. What was earned offline or before the login goes later, with the time since then.
// The log never names the account.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace retro
{
enum class State
{
    Unavailable,        // in test runs
    LoggedOut,
    Working,            // logging in
    Online,
    Offline,            // logged in, but the site can't be reached: tried again in a while
};
struct Status
{
    State state = State::Unavailable;
    bool loggedIn = false;      // a login is kept
    std::string user;
    std::string problem;        // why a login failed
    uint32_t points = 0;        // the account's, in Casual mode
    int waiting = 0;            // earned here, and not there yet
};

// test: only with a stand-in server (NSMB_RA_HOST=127.0.0.1:PORT).
void Start(const std::string& userDir, const std::string& version, bool test);
void SetOn(bool on);                        // achievements are on
void SetPlaying(bool playing);              // the game runs (else the start screen is shown)
void SetWhere(const std::string& where);    // where in it the player is, for the site
void Earned();                              // one was just earned
Status Now();
bool OnAccount(int i);
bool Names(int i, std::string& title, std::string& text);

// Returns its number for Outcome.
unsigned Login(const std::string& user, const std::string& password);
int Outcome(unsigned login, std::string& why);      // 0: not known yet, 1: logged in, -1: not
void Logout();

// Logging in from a phone: a code on the screen leads its camera to a page that this computer serves on its own network, while
// the code is shown (phone.cpp).
struct Phone
{
    enum { Off, Waiting, LoggingIn, Done, Failed } state = Off;
    int size = 0;                       // the code's squares a side, 0: none yet
    std::vector<uint8_t> dark;          // size * size
    std::string problem;
    int secondsLeft = 0;
};
void PhoneStart();                      // again while the code is shown: one for this computer's next address
void PhoneStop();
Phone PhoneNow();                       // has to be asked for all the time that the code is shown

// (for phone.cpp)
bool Test();
}
