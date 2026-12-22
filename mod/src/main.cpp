// access.dll: the Third Age access mod, loaded and hot-reloaded by the loader built into tta.exe (tta_access.cpp).
// Exports access_init / access_shutdown / access_frame / access_string / access_pad (tta_access_api.h); all of them
// run on the game thread.
#include "common.h"
#include "devserver.h"
#include "battle.h"
#include "game.h"
#include "keys.h"
#include "menus.h"
#include "nav.h"
#include "speech.h"

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <deque>
#include <mutex>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifndef ACCESS_BUILD_STAMP
#define ACCESS_BUILD_STAMP "dev"
#endif

namespace acc
{
    const AccessHost *host = nullptr;

    namespace
    {
        FILE *logFile = nullptr;
        std::mutex logMutex;
        std::deque<std::string> logRing;
    }

    std::string str(uint32_t a, size_t max)
    {
        std::string s;
        if (!validPtr(a))
            return s;
        for (size_t i = 0; i < max; ++i)
        {
            const char c = static_cast<char>(r8(a + static_cast<uint32_t>(i)));
            if (!c)
                break;
            s += c;
        }
        return s;
    }

    uint32_t gameFrame() { return r32(0x3b5720); }

    std::wstring dir() { return host->dir; }

    std::string utf8(const std::wstring &w)
    {
        if (w.empty())
            return {};
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        std::string out(static_cast<size_t>(n), '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
        return out;
    }

    void log(const char *format, ...)
    {
        char body[2048];
        va_list args;
        va_start(args, format);
        std::vsnprintf(body, sizeof(body), format, args);
        va_end(args);
        SYSTEMTIME t;
        GetLocalTime(&t);
        char line[2100];
        std::snprintf(line, sizeof(line), "%02u:%02u:%02u.%03u %s", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, body);
        std::lock_guard lock(logMutex);
        if (logFile)
        {
            std::fputs(line, logFile);
            std::fputc('\n', logFile);
            std::fflush(logFile);
        }
        logRing.emplace_back(line);
        if (logRing.size() > 400)
            logRing.pop_front();
    }

    std::vector<std::string> recentLog(size_t n)
    {
        std::lock_guard lock(logMutex);
        const size_t from = logRing.size() > n ? logRing.size() - n : 0;
        return {logRing.begin() + static_cast<ptrdiff_t>(from), logRing.end()};
    }
}

extern "C" __declspec(dllexport) int access_init(const AccessHost *host)
{
    // An older loader (a game started before the loader grew) lacks the fields from request_call on: they stay unused.
    if (!host || host->version != ACCESS_API_VERSION || host->size < offsetof(AccessHost, request_call))
        return 0;
    acc::host = host;
    // The log starts fresh at the game's start and continues across hot reloads. The logs of the three starts before
    // stay as access.1.log (the latest) to access.3.log: a player who restarts the game after a problem and then
    // collects the logs (setup.exe /logs) still sends the start where it happened.
    if (host->loads <= 1)
    {
        const std::wstring base = std::wstring(host->dir) + L"access";
        MoveFileExW((base + L".2.log").c_str(), (base + L".3.log").c_str(), MOVEFILE_REPLACE_EXISTING);
        MoveFileExW((base + L".1.log").c_str(), (base + L".2.log").c_str(), MOVEFILE_REPLACE_EXISTING);
        MoveFileExW((base + L".log").c_str(), (base + L".1.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    acc::logFile = _wfopen((std::wstring(host->dir) + L"access.log").c_str(), host->loads <= 1 ? L"w" : L"a");
    acc::log("ThirdAgeAccess build %s loaded (load %u), game frame %u", ACCESS_BUILD_STAMP, host->loads, acc::gameFrame());
    acc::speechStart();
    acc::devStart();
    acc::gameStart();
    acc::menusReset();
    acc::battleReset();
    acc::navReset();
    if (host->loads <= 1)
    {
        acc::speak("Третья эпоха: мод доступности загружен.", true);
        acc::speak("Всё готово, приятной игры.", false);
    }
    else
        acc::speak("Мод перезагружен.", true);
    return 1;
}

extern "C" __declspec(dllexport) void access_shutdown()
{
    acc::log("shutdown (hot reload)");
    acc::navSave();
    acc::devStop();
    acc::speechStop();
    if (acc::logFile)
    {
        std::fclose(acc::logFile);
        acc::logFile = nullptr;
    }
}

extern "C" __declspec(dllexport) void access_frame()
{
    acc::devRunQueued(); // the dev server's commands, on the game thread
    acc::gameFrameTick();
    acc::menusPoll();
    acc::battleFrame();
    acc::keysFrame();
    acc::navFrame();
}

extern "C" __declspec(dllexport) void access_string(uint32_t key, uint32_t text, uint32_t caller)
{
    acc::onString(key, text, caller);
}

extern "C" __declspec(dllexport) void access_pad(int player, AccessPad *pad)
{
    acc::onPad(player, pad);
}
