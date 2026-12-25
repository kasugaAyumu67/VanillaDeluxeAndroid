// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "retro.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "achievements.h"
#include "http.h"
#include "rc_api_runtime.h"
#include "rc_api_user.h"
#include "../src/util/rc_version.h"

namespace retro
{
namespace
{
constexpr uint32_t kGame = 11729;
constexpr double kPingEvery = 120, kSessionAgain = 300;

double Clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Account { std::string user, token; };
struct Named { std::string title, text; };

// (never destroyed: the thread may still run while the program ends)
struct Shared
{
    std::mutex lock;
    std::condition_variable wake;
    Status status;
    Account login;                               // the one kept
    std::string askedUser, askedPassword;
    bool askLogin = false, askLogout = false, poked = false;
    unsigned asked = 0, done = 0;               // logins
    bool doneWell = false;
    std::string doneWhy;
    bool on = false, playing = false;
    std::string where;
    std::set<uint32_t> onAccount;
    std::map<uint32_t, Named> names;
};
Shared& S()
{
    static Shared* s = new Shared;
    return *s;
}

std::filesystem::path folder;
std::string userAgent, testHost;

const rc_api_host_t* Host()
{
    static rc_api_host_t h;
    if (testHost.empty()) return nullptr;
    h.host = testHost.c_str();
    return &h;
}

// ---------------------------------------------------------------- files

std::filesystem::path LoginPath() { return folder / "retroachievements.txt"; }
std::filesystem::path SetPath() { return folder / "cache" / "retroachievements_set.json"; }

FILE* Open(const std::filesystem::path& path, const char* mode)
{
#ifdef _WIN32
    return _wfopen(path.c_str(), *mode == 'r' ? L"rb" : L"wb");
#else
    return fopen(path.c_str(), mode);
#endif
}

bool ReadFile(const std::filesystem::path& path, std::string& out)
{
    FILE* f = Open(path, "rb");
    if (!f) return false;
    char part[8192];
    out.clear();
    for (size_t n; (n = fread(part, 1, sizeof part, f)) > 0;) out.append(part, n);
    fclose(f);
    return true;
}

bool WriteFile(const std::filesystem::path& path, const std::string& text)
{
    std::error_code e;
    std::filesystem::create_directories(path.parent_path(), e);
    std::filesystem::path next = path;
    next += ".new";
    FILE* f = Open(next, "wb");
    if (!f) return false;
    const bool written = fwrite(text.data(), 1, text.size(), f) == text.size();
    if (fclose(f) != 0 || !written) return false;
    std::filesystem::rename(next, path, e);
    return !e;
}

Account ReadLogin()
{
    Account l;
    std::string text;
    if (!ReadFile(LoginPath(), text)) return l;
    for (size_t at = 0; at < text.size();)
    {
        const size_t end = std::min(text.find('\n', at), text.size());
        std::string line = text.substr(at, end - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 5, "user ") == 0) l.user = line.substr(5);
        if (line.compare(0, 6, "token ") == 0) l.token = line.substr(6);
        at = end + 1;
    }
    return l.user.empty() || l.token.empty() ? Account() : l;
}

void ForgetLogin()
{
    std::error_code e;
    std::filesystem::remove(LoginPath(), e);
}

// ---------------------------------------------------------------- requests

enum class Came { Well, Later, Refused };

// Worth another try: no answer, or the site is busy or down.
bool Again(const http::Reply& r)
{
    if (r.status <= 0 || r.body.empty()) return true;
    switch (r.status)
    {
    case 408: case 429: case 500: case 502: case 503: case 504: case 521: case 522: case 523: case 524: case 525: return true;
    default: return false;
    }
}

http::Reply Send(rc_api_request_t& request)
{
    http::Reply r = http::Post(request.url, request.post_data ? request.post_data : "",
                               request.content_type ? request.content_type : "application/x-www-form-urlencoded", userAgent);
    if (request.post_data) memset((char*)request.post_data, 0, strlen(request.post_data));      // (it may hold the password)
    rc_api_destroy_request(&request);
    if (!r.status) fprintf(stderr, "retroachievements: no answer (error %lu)\n", r.error);
    return r;
}

rc_api_server_response_t Answer(const http::Reply& r)
{
    rc_api_server_response_t a{};
    a.body = r.body.c_str();
    a.body_length = r.body.size();
    a.http_status_code = r.status > 0 ? r.status : RC_API_SERVER_RESPONSE_RETRYABLE_CLIENT_ERROR;
    return a;
}

// What the site says, without the account's name.
std::string Said(const char* message, const std::string& user)
{
    std::string s = message && *message ? message : "no reason given";
    for (size_t at; !user.empty() && (at = s.find(user)) != std::string::npos;) s.replace(at, user.size(), "the account");
    return s;
}

void SetState(State state, const std::string& problem = {})
{
    std::lock_guard<std::mutex> l(S().lock);
    S().status.state = state;
    S().status.problem = problem;
}

// ---------------------------------------------------------------- the thread's

Account account;
std::set<uint32_t> refused;                     // not sent again before the next session
bool haveSet = false;

Came LogIn(const std::string& user, const std::string& password, const std::string& token)
{
    rc_api_login_request_t q{};
    q.username = user.c_str();
    q.api_token = token.empty() ? nullptr : token.c_str();
    q.password = token.empty() ? password.c_str() : nullptr;
    rc_api_request_t request;
    if (rc_api_init_login_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
    const http::Reply r = Send(request);
    rc_api_login_response_t out;
    const rc_api_server_response_t answer = Answer(r);
    const bool read = rc_api_process_login_server_response(&out, &answer) == RC_OK;
    Came came = Came::Well;
    if (read && out.response.succeeded && out.api_token && out.username)
    {
        account = {out.username, out.api_token};
        {
            std::lock_guard<std::mutex> l(S().lock);
            S().login = account;
            S().status.user = account.user;
            S().status.points = out.score_casual;
        }
        if (token.empty() && !WriteFile(LoginPath(), "user " + account.user + "\ntoken " + account.token + "\n"))
            fprintf(stderr, "retroachievements: error: the login could not be kept\n");
        fprintf(stderr, "retroachievements: logged in%s\n", token.empty() ? "" : " (with the login kept)");
        SetState(State::Online);
    }
    else if (Again(r)) came = Came::Later;
    else
    {
        const std::string said = Said(out.response.error_message, user);
        fprintf(stderr, "retroachievements: the login was refused (%d): %s\n", r.status, said.c_str());
        SetState(State::LoggedOut, said);
        came = Came::Refused;
    }
    rc_api_destroy_login_response(&out);
    return came;
}

bool TakeSet(const std::string& body, int status, std::string& said)
{
    rc_api_fetch_game_data_response_t out;
    rc_api_server_response_t answer{};
    answer.body = body.c_str();
    answer.body_length = body.size();
    answer.http_status_code = status;
    const bool good = rc_api_process_fetch_game_data_server_response(&out, &answer) == RC_OK && out.response.succeeded && out.id == kGame;
    if (good)
    {
        std::lock_guard<std::mutex> l(S().lock);
        S().names.clear();
        for (uint32_t i = 0; i < out.num_achievements; i++)
        {
            const rc_api_achievement_definition_t& a = out.achievements[i];
            if (a.category == RC_ACHIEVEMENT_CATEGORY_PROMOTED && a.title)
                S().names[a.id] = {a.title, a.description ? a.description : ""};
        }
    }
    else said = Said(out.response.error_message, account.user);
    rc_api_destroy_fetch_game_data_response(&out);
    return good;
}

Came FetchSet()
{
    rc_api_fetch_game_data_request_t q{};
    q.username = account.user.c_str();
    q.api_token = account.token.c_str();
    q.game_id = kGame;
    rc_api_request_t request;
    if (rc_api_init_fetch_game_data_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
    const http::Reply r = Send(request);
    if (Again(r)) return Came::Later;
    std::string said;
    if (!TakeSet(r.body, r.status, said))
    {
        fprintf(stderr, "retroachievements: the set could not be read (%d): %s\n", r.status, said.c_str());
        return Came::Refused;
    }
    haveSet = true;
    WriteFile(SetPath(), r.body);               // (its names, for when the site can't be reached)
    int ours = 0;
    std::lock_guard<std::mutex> l(S().lock);
    for (int i = 0; i < achievements::Count(); i++) ours += (int)S().names.count(achievements::Get(i).number);
    fprintf(stderr, "retroachievements: the set has %zu achievements, %d of the %d here are in it\n", S().names.size(), ours, achievements::Count());
    return Came::Well;
}

// What the account has, while the game isn't played yet: a session's answer has it too.
Came FetchUnlocks()
{
    rc_api_fetch_user_unlocks_request_t q{};
    q.username = account.user.c_str();
    q.api_token = account.token.c_str();
    q.game_id = kGame;
    rc_api_request_t request;
    if (rc_api_init_fetch_user_unlocks_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
    const http::Reply r = Send(request);
    if (Again(r)) return Came::Later;
    rc_api_fetch_user_unlocks_response_t out;
    const rc_api_server_response_t answer = Answer(r);
    if (rc_api_process_fetch_user_unlocks_server_response(&out, &answer) == RC_OK && out.response.succeeded)
    {
        std::lock_guard<std::mutex> l(S().lock);
        for (uint32_t i = 0; i < out.num_achievement_ids; i++) S().onAccount.insert(out.achievement_ids[i]);
        fprintf(stderr, "retroachievements: the account has %zu of the set\n", S().onAccount.size());
    }
    else fprintf(stderr, "retroachievements: no list of what the account has (%d): %s\n", r.status, Said(out.response.error_message, account.user).c_str());
    rc_api_destroy_fetch_user_unlocks_response(&out);
    return Came::Well;
}

Came StartSession()
{
    rc_api_start_session_request_t q{};
    q.username = account.user.c_str();
    q.api_token = account.token.c_str();
    q.game_id = kGame;
    rc_api_request_t request;
    if (rc_api_init_start_session_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
    const http::Reply r = Send(request);
    rc_api_start_session_response_t out;
    const rc_api_server_response_t answer = Answer(r);
    const bool read = rc_api_process_start_session_server_response(&out, &answer) == RC_OK;
    Came came = Came::Well;
    if (read && out.response.succeeded)
    {
        refused.clear();
        std::lock_guard<std::mutex> l(S().lock);
        S().onAccount.clear();
        for (uint32_t i = 0; i < out.num_unlocks; i++) S().onAccount.insert(out.unlocks[i].achievement_id);
        for (uint32_t i = 0; i < out.num_hardcore_unlocks; i++) S().onAccount.insert(out.hardcore_unlocks[i].achievement_id);
        fprintf(stderr, "retroachievements: a session began, the account has %zu of the set\n", S().onAccount.size());
    }
    else if (Again(r)) came = Came::Later;
    else
    {
        fprintf(stderr, "retroachievements: no session (%d): %s\n", r.status, Said(out.response.error_message, account.user).c_str());
        came = Came::Refused;
    }
    rc_api_destroy_start_session_response(&out);
    return came;
}

Came Award(int i, int64_t when)
{
    const uint32_t number = achievements::Get(i).number;
    const int64_t ago = std::max<int64_t>(0, (int64_t)time(nullptr) - when);
    // (if it is refused with the time since then, once more without)
    for (int tries = ago > 10 ? 0 : 1; tries < 2; tries++)
    {
        rc_api_award_achievement_request_t q{};
        q.username = account.user.c_str();
        q.api_token = account.token.c_str();
        q.achievement_id = number;
        q.hardcore = 0;
        q.seconds_since_unlock = tries ? 0 : (uint32_t)std::min<int64_t>(ago, INT32_MAX);
        rc_api_request_t request;
        if (rc_api_init_award_achievement_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
        const http::Reply r = Send(request);
        rc_api_award_achievement_response_t out;
        const rc_api_server_response_t answer = Answer(r);
        const bool well = rc_api_process_award_achievement_server_response(&out, &answer) == RC_OK && out.response.succeeded;
        const std::string said = Said(out.response.error_message, account.user);
        if (well)
        {
            std::lock_guard<std::mutex> l(S().lock);
            S().onAccount.insert(number);
            if (out.new_player_score_casual) S().status.points = out.new_player_score_casual;
        }
        rc_api_destroy_award_achievement_response(&out);
        if (well)
        {
            fprintf(stderr, "retroachievements: sent %s (%u)\n", achievements::Get(i).key, number);
            return Came::Well;
        }
        if (Again(r)) return Came::Later;
        fprintf(stderr, "retroachievements: %s (%u) was refused (%d): %s\n", achievements::Get(i).key, number, r.status, said.c_str());
    }
    return Came::Refused;
}

Came Ping()
{
    std::string where;
    {
        std::lock_guard<std::mutex> l(S().lock);
        where = S().where.empty() ? "Playing" : S().where;
    }
    rc_api_ping_request_t q{};
    q.username = account.user.c_str();
    q.api_token = account.token.c_str();
    q.game_id = kGame;
    q.rich_presence = where.c_str();
    rc_api_request_t request;
    if (rc_api_init_ping_request_hosted(&request, &q, Host()) != RC_OK) return Came::Refused;
    const http::Reply r = Send(request);
    rc_api_ping_response_t out;
    const rc_api_server_response_t answer = Answer(r);
    const bool well = rc_api_process_ping_server_response(&out, &answer) == RC_OK && out.response.succeeded;
    rc_api_destroy_ping_response(&out);
    return well ? Came::Well : Again(r) ? Came::Later : Came::Refused;
}

// Everything earned here that the account doesn't have.
Came SendEarned(bool send)
{
    Came came = Came::Well;
    int waiting = 0;
    for (int i = 0; i < achievements::Count(); i++)
    {
        const int64_t when = achievements::When(i);
        const uint32_t number = achievements::Get(i).number;
        {
            std::lock_guard<std::mutex> l(S().lock);
            if (!when || S().onAccount.count(number) || (haveSet && !S().names.count(number))) continue;
        }
        if (send && came == Came::Well && !refused.count(number))
        {
            const Came sent = Award(i, when);
            if (sent == Came::Well) continue;
            if (sent == Came::Later) came = sent;
            else refused.insert(number);
        }
        waiting++;
    }
    std::lock_guard<std::mutex> l(S().lock);
    S().status.waiting = waiting;
    return came;
}

void Run()
{
    Shared& s = S();
    bool checked = false, session = false;      // the login was good since the start; the site knows that the game runs
    bool haveUnlocks = false;                   // what the account has was asked for
    double nextTry = 0, nextPing = 0, wait = 30;
    fprintf(stderr, "retroachievements: as %s%s\n", userAgent.c_str(), testHost.empty() ? "" : ", with a stand-in server");
    for (;;)
    {
        std::unique_lock<std::mutex> l(s.lock);
        s.wake.wait_for(l, std::chrono::seconds(1), [&] { return s.askLogin || s.askLogout || s.poked; });
        const bool login = s.askLogin, logout = s.askLogout, poked = s.poked, on = s.on, playing = s.playing;
        const unsigned number = s.asked;
        const std::string user = s.askedUser;
        std::string password;
        password.swap(s.askedPassword);
        s.askLogin = s.askLogout = s.poked = false;
        if (logout)
        {
            s.login = Account();
            s.status = Status();
            s.status.state = State::LoggedOut;
            s.onAccount.clear();
            s.names.clear();
        }
        if (account.token.empty()) account = s.login;
        l.unlock();

        if (logout)
        {
            ForgetLogin();
            account = Account();
            checked = session = haveSet = haveUnlocks = false;
            fprintf(stderr, "retroachievements: logged out\n");
        }
        if (login)
        {
            session = false;
            const Came came = LogIn(user, password, "");
            std::fill(password.begin(), password.end(), '\0');
            if (came == Came::Later) SetState(State::LoggedOut, "RetroAchievements can't be reached.");
            if (came == Came::Well) checked = true, nextTry = 0, wait = 30;
            l.lock();
            s.done = number;
            s.doneWell = came == Came::Well;
            s.doneWhy = s.status.problem;
            l.unlock();
        }
        if (account.token.empty() || !on) continue;
        const double now = Clock();
        if (now < nextTry && !(poked && session)) continue;

        Came came = Came::Well;
        if (!checked)
        {
            came = LogIn(account.user, "", account.token);
            if (came == Came::Refused)
            {
                ForgetLogin();
                account = Account();
                l.lock();
                s.login = Account();
                l.unlock();
                continue;
            }
            checked = came == Came::Well;
        }
        if (!playing) session = false;
        if (came == Came::Well && !haveSet)
        {
            came = FetchSet();
            if (came == Came::Refused)
            {
                nextTry = now + kSessionAgain;
                continue;
            }
        }
        if (came == Came::Well && !playing && !haveUnlocks)
        {
            came = FetchUnlocks();
            haveUnlocks = came == Came::Well;
        }
        if (came == Came::Well && playing && !session)
        {
            came = StartSession();
            if (came == Came::Refused)
            {
                nextTry = now + kSessionAgain;
                continue;
            }
            if (came == Came::Well) session = true, nextPing = 0;
        }
        if (came == Came::Well) came = SendEarned(session);
        if (came == Came::Well && session && now >= nextPing)
        {
            if (Ping() == Came::Later) came = Came::Later;
            nextPing = now + kPingEvery;
        }
        if (came == Came::Later)
        {
            SetState(State::Offline);
            fprintf(stderr, "retroachievements: can't be reached, again in %.0f s\n", wait);
            nextTry = now + wait;
            wait = std::min(wait * 2, 300.0);
        }
        else
        {
            SetState(State::Online);
            wait = 30;
            nextTry = now + 5;
        }
    }
}
}

void Start(const std::string& userDir, const std::string& version, bool test)
{
    const char* host = getenv("NSMB_RA_HOST");
    testHost = host ? host : "";
    if (test && testHost.empty()) return;
    folder = std::filesystem::u8path(userDir);
#ifdef _WIN32
    const char* const system = "Windows";
#else
    const char* const system = "Linux";
#endif
    userAgent = "Replumbed/" + version + " (" + system + "; x86-64; +https://github.com/gminustwo/replumbed) rcheevos/" RCHEEVOS_VERSION_STRING;
    Shared& s = S();
    {
        std::lock_guard<std::mutex> l(s.lock);
        s.login = ReadLogin();
        s.status.state = s.login.token.empty() ? State::LoggedOut : State::Working;
        s.status.user = s.login.user;
    }
    std::string set, said;
    if (!s.login.token.empty() && ReadFile(SetPath(), set)) TakeSet(set, 200, said);
    std::thread(Run).detach();
}

bool Test() { return !testHost.empty(); }

void SetOn(bool on)
{
    std::lock_guard<std::mutex> l(S().lock);
    S().on = on;
}

void SetPlaying(bool playing)
{
    std::lock_guard<std::mutex> l(S().lock);
    S().playing = playing;
}

void SetWhere(const std::string& where)
{
    std::lock_guard<std::mutex> l(S().lock);
    S().where = where;
}

void Earned()
{
    std::lock_guard<std::mutex> l(S().lock);
    S().poked = true;
    S().wake.notify_one();
}

Status Now()
{
    std::lock_guard<std::mutex> l(S().lock);
    Status st = S().status;
    st.loggedIn = !S().login.token.empty();
    return st;
}

bool OnAccount(int i)
{
    std::lock_guard<std::mutex> l(S().lock);
    return S().onAccount.count(achievements::Get(i).number) != 0;
}

bool Names(int i, std::string& title, std::string& text)
{
    std::lock_guard<std::mutex> l(S().lock);
    const auto it = S().names.find(achievements::Get(i).number);
    if (S().login.token.empty() || it == S().names.end()) return false;
    title = it->second.title;
    text = it->second.text;
    return true;
}

unsigned Login(const std::string& user, const std::string& password)
{
    std::lock_guard<std::mutex> l(S().lock);
    if (S().status.state == State::Unavailable) return 0;
    S().askedUser = user;
    S().askedPassword = password;
    S().askLogin = true;
    S().status.state = State::Working;
    S().status.problem.clear();
    S().wake.notify_one();
    return ++S().asked;
}

int Outcome(unsigned login, std::string& why)
{
    std::lock_guard<std::mutex> l(S().lock);
    if (!login || S().done < login) return 0;
    why = S().doneWhy;
    return S().doneWell ? 1 : -1;
}

void Logout()
{
    std::lock_guard<std::mutex> l(S().lock);
    S().askLogout = true;
    S().wake.notify_one();
}
}
