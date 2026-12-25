// Logging in to RetroAchievements from a phone (retro.h).
//
// The page is at a path of random letters on this computer, for as long as the code is shown, 5 minutes at most, and for one
// try. The password doesn't cross the network as it is typed: the code has a key after its "#", which browsers never send, and
// the page mixes the password with it. The log has neither the account's name nor this computer's address.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#define _CRT_RAND_S
#include "retro.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#define strncasecmp _strnicmp
using Length = int;
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <strings.h>
#include <sys/random.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using SOCKET = int;
using Length = socklen_t;
#define INVALID_SOCKET (-1)
#define SD_SEND SHUT_WR
#define closesocket close
#endif

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

#include "qrcodegen.h"

namespace retro
{
namespace
{
constexpr int kKey = 64, kSecret = 16;          // the key's length is the longest password's
constexpr double kCodeLasts = 300, kUnseen = 3;
constexpr int kPort = 45371;                    // the same each time: browsers keep logins by it

double Clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Shared
{
    std::mutex lock;
    Phone phone;
    bool running = false, stop = false, next = false;
    double seen = 0;
};
Shared& S()
{
    static Shared* s = new Shared;
    return *s;
}

void Set(decltype(Phone::state) state, const std::string& problem = {})
{
    std::lock_guard<std::mutex> l(S().lock);
    S().phone.state = state;
    S().phone.problem = problem;
}

bool Random(uint8_t* to, int count)
{
#ifdef _WIN32
    for (int i = 0; i < count; i++)
    {
        unsigned v;
        if (rand_s(&v)) return false;
        to[i] = (uint8_t)v;
    }
    return true;
#else
    return getrandom(to, (size_t)count, 0) == count;
#endif
}

std::string Base64(const uint8_t* from, int count)
{
    static const char k[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string out;
    uint32_t held = 0;
    int bits = 0;
    for (int i = 0; i < count; i++)
    {
        held = held << 8 | from[i];
        for (bits += 8; bits >= 6;) bits -= 6, out += k[held >> bits & 63];
    }
    if (bits) out += k[held << (6 - bits) & 63];
    return out;
}

int Hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

// A field of a form that a page sent.
std::string Field(const std::string& body, const std::string& name)
{
    for (size_t at = 0; at < body.size();)
    {
        const size_t end = std::min(body.find('&', at), body.size());
        if (body.compare(at, name.size() + 1, name + "=") == 0)
        {
            std::string out;
            for (size_t i = at + name.size() + 1; i < end; i++)
            {
                if (body[i] == '%' && i + 2 < end && Hex(body[i + 1]) >= 0 && Hex(body[i + 2]) >= 0)
                    out += (char)(Hex(body[i + 1]) << 4 | Hex(body[i + 2])), i += 2;
                else out += body[i] == '+' ? ' ' : body[i];
            }
            return out;
        }
        at = end + 1;
    }
    return {};
}

std::string Json(const std::string& text)
{
    std::string out;
    for (const char c : text)
    {
        if (c == '"' || c == '\\') out += '\\';
        out += (unsigned char)c < 0x20 ? ' ' : c;
    }
    return out;
}

// ---------------------------------------------------------------- this computer's address

#ifdef _WIN32
// A VPN's or a virtual machine's: no phone reaches it.
bool Virtual(const wchar_t* name)
{
    static const wchar_t* const kinds[] = {L"vpn", L"tap-", L"tap ", L"tun", L"wireguard", L"nordlynx", L"virtual", L"hyper-v", L"vethernet",
                                           L"vmware", L"vbox", L"loopback", L"bluetooth", L"zerotier", L"tailscale", L"hamachi", L"docker",
                                           L"wsl", L"npcap", L"pseudo"};
    std::wstring low = name ? name : L"";
    for (wchar_t& c : low) c = (wchar_t)towlower(c);
    for (const wchar_t* k : kinds)
        if (low.find(k) != std::wstring::npos) return true;
    return false;
}
#endif

// The likeliest first: with a way out, Wi-Fi or Ethernet, in a home network's range.
std::vector<uint32_t> Addresses()
{
    struct Found { uint32_t address; int score; };
    std::vector<Found> found, others;
    // (a home network's range; 100.64.0.0/10 is what VPNs use)
    const auto range = [](uint32_t ip) { return ip >> 16 == 0xC0A8 ? 3 : ip >> 24 == 10 || ip >> 20 == 0xAC1 ? 1 : ip >> 22 == (100u << 2 | 1) ? -2 : 0; };
#ifdef _WIN32
    std::vector<uint8_t> room(32768);
    ULONG size = (ULONG)room.size();
    const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG error = GetAdaptersAddresses(AF_INET, flags, nullptr, (IP_ADAPTER_ADDRESSES*)room.data(), &size);
    if (error == ERROR_BUFFER_OVERFLOW)
    {
        room.resize(size);
        error = GetAdaptersAddresses(AF_INET, flags, nullptr, (IP_ADAPTER_ADDRESSES*)room.data(), &size);
    }
    if (error != NO_ERROR) return {};
    for (const IP_ADAPTER_ADDRESSES* a = (IP_ADAPTER_ADDRESSES*)room.data(); a; a = a->Next)
    {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK || a->IfType == IF_TYPE_TUNNEL || a->IfType == IF_TYPE_PPP) continue;
        const bool useless = Virtual(a->FriendlyName) || Virtual(a->Description);
        for (const IP_ADAPTER_UNICAST_ADDRESS* u = a->FirstUnicastAddress; u; u = u->Next)
        {
            if (!u->Address.lpSockaddr || u->Address.lpSockaddr->sa_family != AF_INET) continue;
            const uint32_t ip = ntohl(((const sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr);
            if (!ip || ip >> 24 == 127 || ip >> 16 == 0xA9FE) continue;
            (useless ? others : found).push_back({ip, range(ip) + (a->FirstGatewayAddress ? 4 : 0)
                                                          + (a->IfType == IF_TYPE_IEEE80211 || a->IfType == IF_TYPE_ETHERNET_CSMACD ? 2 : 0)});
        }
    }
#else
    std::string out;                                    // the one with the way out: the route to 0.0.0.0
    if (FILE* f = fopen("/proc/net/route", "r"))
    {
        char line[256], name[64];
        unsigned to = 1;
        while (out.empty() && fgets(line, sizeof line, f))
            if (sscanf(line, "%63s %x", name, &to) == 2 && to == 0) out = name;
        fclose(f);
    }
    ifaddrs* all = nullptr;
    if (getifaddrs(&all) != 0) return {};
    for (const ifaddrs* a = all; a; a = a->ifa_next)
    {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP) || a->ifa_flags & (IFF_LOOPBACK | IFF_POINTOPOINT)) continue;
        const uint32_t ip = ntohl(((const sockaddr_in*)a->ifa_addr)->sin_addr.s_addr);
        if (!ip || ip >> 16 == 0xA9FE) continue;
        const std::string name = a->ifa_name;           // (wlan0, wlp3s0, eth0, enp2s0: real ones)
        const bool real = name.compare(0, 2, "wl") == 0 || name.compare(0, 2, "en") == 0 || name.compare(0, 3, "eth") == 0;
        (real ? found : others).push_back({ip, range(ip) + (name == out ? 6 : 0)});
    }
    freeifaddrs(all);
#endif
    if (found.empty()) found = others;
    std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
    std::vector<uint32_t> list;
    for (const Found& f : found) list.push_back(f.address);
    return list;
}

// ---------------------------------------------------------------- the page

const char kPage[] = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex">
<title>Replumbed: RetroAchievements</title>
<style>
body{margin:0;background:#02200d;color:#fff;font:17px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{background:#00b454;border-bottom:3px solid #fff;padding:12px 18px;font-weight:700;font-size:20px}
main{max-width:30em;margin:0 auto;padding:22px 18px 40px}
label{display:block;color:#ffd626;font-weight:600;margin:16px 0 6px}
input{box-sizing:border-box;width:100%;padding:12px;font-size:18px;color:#fff;background:#063a18;border:2px solid #1e8e41;border-radius:9px}
input:focus{outline:none;border-color:#ffd626}
button{margin-top:22px;width:100%;padding:14px;font-size:18px;font-weight:700;color:#003f12;background:#ffd626;border:2px solid #fff;border-radius:9px}
button:disabled,input:disabled{opacity:.45}
#s{margin-top:18px;min-height:1.5em;color:#ffd626;font-weight:600}
</style></head><body><header>New Super Mario Bros.</header><main>
<form id="f"><label for="u">RetroAchievements username</label>
<input id="u" name="username" autocomplete="username" autocapitalize="off" autocorrect="off" spellcheck="false" maxlength="63" required>
<label for="p">Password</label><input id="p" name="password" type="password" autocomplete="current-password" required>
<button id="b">Log in</button></form><p id="s" role="status"></p></main>
<script>
(function(){
var f=document.getElementById('f'),u=document.getElementById('u'),p=document.getElementById('p'),b=document.getElementById('b'),
s=document.getElementById('s'),key=null;
try{var h=location.hash.slice(1).replace(/-/g,'+').replace(/_/g,'/');
if(h){var t=atob(h+'==='.slice((h.length+3)%4));key=new Uint8Array(t.length);for(var i=0;i<t.length;i++)key[i]=t.charCodeAt(i);}}catch(e){key=null;}
if(history.replaceState)history.replaceState(null,'',location.pathname);
function say(t){s.textContent=t;}
function shut(){u.disabled=p.disabled=b.disabled=true;}
if(!key||key.length!==64){say('Scan the code on your screen.');shut();return;}
f.addEventListener('submit',function(e){
e.preventDefault();
var pw=new TextEncoder().encode(p.value);
if(pw.length>key.length){say('This password is too long for this page.');return;}
var x='';for(var i=0;i<key.length;i++){var v=(i<pw.length?pw[i]:0)^key[i];x+=(v<16?'0':'')+v.toString(16);}
key=null;b.disabled=true;say('Logging in...');
var r=new XMLHttpRequest();r.open('POST',location.pathname);
r.setRequestHeader('Content-Type','application/x-www-form-urlencoded');r.timeout=120000;
r.onload=function(){var j=null;try{j=JSON.parse(r.responseText);}catch(e){}
if(j&&j.ok){f.style.display='none';say(j.msg);return;}
p.value='';shut();say(j&&j.msg?j.msg:'The game sent no answer.');};
r.onerror=r.ontimeout=function(){p.value='';shut();say('The game sent no answer.');};
r.send('u='+encodeURIComponent(u.value.trim())+'&p='+x);
});
})();
</script></body></html>
)PAGE";

void Reply(SOCKET c, const char* status, const char* type, const std::string& body)
{
    const std::string all = std::string("HTTP/1.1 ") + status + "\r\nContent-Type: " + type + "; charset=utf-8\r\nContent-Length: "
        + std::to_string(body.size()) + "\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
          "Connection: close\r\n\r\n" + body;
    for (size_t at = 0; at < all.size();)
    {
        const int n = send(c, all.data() + at, (int)(all.size() - at), 0);
        if (n <= 0) return;
        at += (size_t)n;
    }
}

bool Readable(SOCKET s, int milliseconds)
{
    fd_set set;
    FD_ZERO(&set);
    FD_SET(s, &set);
    timeval t{0, milliseconds * 1000};
    return select((int)s + 1, &set, nullptr, nullptr, &t) > 0;
}

// A whole request, within 5 seconds and 8 KB.
bool ReadRequest(SOCKET c, std::string& method, std::string& path, std::string& body)
{
    std::string all;
    size_t head = std::string::npos, want = 0;
    for (const double until = Clock() + 5; head == std::string::npos || all.size() < want;)
    {
        if (Clock() > until || all.size() > 8192) return false;
        if (!Readable(c, 200)) continue;
        char part[2048];
        const int n = recv(c, part, sizeof part, 0);
        if (n <= 0) return false;
        all.append(part, (size_t)n);
        if (head != std::string::npos || (head = all.find("\r\n\r\n")) == std::string::npos) continue;
        size_t length = 0;
        for (size_t at = all.find("\r\n"); at < head; at = all.find("\r\n", at + 2))
            if (!strncasecmp(all.c_str() + at + 2, "content-length:", 15)) length = strtoul(all.c_str() + at + 17, nullptr, 10);
        if (length > 4096) return false;
        want = head + 4 + length;
    }
    const size_t a = all.find(' '), b = a == std::string::npos ? a : all.find(' ', a + 1);
    if (b == std::string::npos || b > head) return false;
    method = all.substr(0, a);
    path = all.substr(a + 1, b - a - 1);
    body = all.substr(head + 4, want - head - 4);
    std::fill(all.begin(), all.end(), '\0');
    return true;
}

// What the page sent: the name, and the password mixed with the key. problem: for the screen, if it failed.
bool LoginFrom(SOCKET c, const std::string& body, const uint8_t* key, std::string& problem)
{
    const std::string user = Field(body, "u"), mixed = Field(body, "p");
    std::string password, said = "Logged in.";
    if (mixed.size() == 2 * kKey)
        for (int i = 0; i < kKey; i++)
        {
            const int high = Hex(mixed[2 * i]), low = Hex(mixed[2 * i + 1]);
            const char ch = high < 0 || low < 0 ? '\0' : (char)((high << 4 | low) ^ key[i]);
            if (!ch) break;
            password += ch;
        }
    int came = -1;
    if (user.empty() || password.empty()) problem = "The phone sent no login.";
    else
    {
        Set(Phone::LoggingIn);
        const unsigned number = Login(user, password);
        for (const double until = Clock() + 100; number && !(came = Outcome(number, problem)) && Clock() < until;) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (came < 1 && problem.empty()) problem = "RetroAchievements can't be reached.";
    }
    std::fill(password.begin(), password.end(), '\0');
    if (came != 1) said = problem;
    Reply(c, "200 OK", "application/json", std::string("{\"ok\":") + (came == 1 ? "true" : "false") + ",\"msg\":\"" + Json(said) + "\"}");
    return came == 1;
}

void Serve()
{
#ifdef _WIN32
    WSADATA started;
    WSAStartup(MAKEWORD(2, 2), &started);
#endif
    const std::vector<uint32_t> addresses = Test() ? std::vector<uint32_t>{0x7F000001} : Addresses();
    std::string failed, why;
    SOCKET door = INVALID_SOCKET;
    int port = 0;
    if (addresses.empty()) failed = "This computer is on no network.";
    else
    {
        sockaddr_in a{};
        Length size = sizeof a;
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(Test() ? INADDR_LOOPBACK : INADDR_ANY);
        a.sin_port = htons(kPort);
        door = socket(AF_INET, SOCK_STREAM, 0);
        bool bound = door != INVALID_SOCKET && bind(door, (sockaddr*)&a, sizeof a) == 0;
        if (!bound && door != INVALID_SOCKET)   // (taken: any other)
        {
            a.sin_port = 0;
            bound = bind(door, (sockaddr*)&a, sizeof a) == 0;
        }
        if (!bound || listen(door, 4) || getsockname(door, (sockaddr*)&a, &size)) failed = "The page could not be opened.";
        port = ntohs(a.sin_port);
    }
    if (failed.empty()) fprintf(stderr, "retroachievements: phone login: the page is there, port %d, %zu addresses\n", port, addresses.size());

    uint8_t key[kKey] = {}, secret[kSecret] = {};
    std::string path;
    size_t pick = 0;
    bool fresh = true, done = false;
    double until = 0;
    while (failed.empty() && why.empty())
    {
        if (fresh)
        {
            fresh = false;
            static uint8_t code[qrcodegen_BUFFER_LEN_MAX], work[qrcodegen_BUFFER_LEN_MAX];
            const uint32_t ip = addresses[pick];
            if (!Random(key, kKey) || !Random(secret, kSecret)) { failed = "The code could not be made."; break; }
            path = "/" + Base64(secret, kSecret);
            char url[256];
            snprintf(url, sizeof url, "http://%u.%u.%u.%u:%d%s#%s", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255, port, path.c_str(),
                     Base64(key, kKey).c_str());
            if (Test()) fprintf(stderr, "test: phone login at %s\n", url);
            if (!qrcodegen_encodeText(url, work, code, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true))
            {
                failed = "The code could not be made.";
                break;
            }
            std::lock_guard<std::mutex> l(S().lock);
            Phone& p = S().phone;
            p.size = qrcodegen_getSize(code);
            p.dark.resize((size_t)p.size * p.size);
            for (int i = 0; i < p.size * p.size; i++) p.dark[(size_t)i] = qrcodegen_getModule(code, i % p.size, i / p.size);
            p.state = Phone::Waiting;
            until = Clock() + kCodeLasts;
        }
        {
            std::lock_guard<std::mutex> l(S().lock);
            Shared& s = S();
            const double now = Clock();
            s.phone.secondsLeft = std::max(0, (int)(until - now + 0.999));
            if (s.stop || now > s.seen + kUnseen) why = "closed";
            else if (now >= until) why = "the time is over", done = true;
            else if (s.next) pick = (pick + 1) % addresses.size(), fresh = true;
            s.next = false;
        }
        if (!why.empty() || fresh || !Readable(door, 250)) continue;
        const SOCKET c = accept(door, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        std::string method, asked, body, problem;
        if (ReadRequest(c, method, asked, body))
        {
            if (asked != path) Reply(c, "404 Not Found", "text/plain", "Not found\n");
            else if (method == "GET") Reply(c, "200 OK", "text/html", kPage);
            else if (method == "POST")
            {
                const bool in = LoginFrom(c, body, key, problem);
                fresh = !in;                    // (one try for each code)
                if (in) why = "logged in";
                Set(in ? Phone::Done : Phone::Waiting, problem);
            }
            else Reply(c, "405 Method Not Allowed", "text/plain", "\n");
        }
        std::fill(body.begin(), body.end(), '\0');
        shutdown(c, SD_SEND);
        closesocket(c);
    }
    if (door != INVALID_SOCKET) closesocket(door);
    memset(key, 0, sizeof key);
#ifdef _WIN32
    WSACleanup();
#endif
    fprintf(stderr, "retroachievements: phone login: %s\n", failed.empty() ? why.c_str() : failed.c_str());
    std::lock_guard<std::mutex> l(S().lock);
    Phone& p = S().phone;
    if (!failed.empty()) p.state = Phone::Failed, p.problem = failed;
    else if (done || p.state != Phone::Done) p.state = Phone::Off;
    p.size = p.secondsLeft = 0;
    p.dark.clear();
    S().running = false;
}
}

void PhoneStart()
{
    std::lock_guard<std::mutex> l(S().lock);
    Shared& s = S();
    if (s.running)
    {
        s.next = s.phone.state == Phone::Waiting;
        return;
    }
    s.phone = Phone();
    s.phone.state = Phone::Waiting;
    s.running = true;
    s.stop = s.next = false;
    s.seen = Clock();
    std::thread(Serve).detach();
}

void PhoneStop()
{
    std::lock_guard<std::mutex> l(S().lock);
    S().stop = S().running;
}

Phone PhoneNow()
{
    std::lock_guard<std::mutex> l(S().lock);
    S().seen = Clock();
    return S().phone;
}
}
