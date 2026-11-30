// The Third Age access mod's loader (ThirdAgeAccess project, not part of TLOTR_TTA_Recomp): makes the game playable
// blind with a screen reader. Copied into the port's runtime/ by the project's port_mod\apply_patch.py.
//
// This file stays thin and owns every hook; the mod itself is access.dll in the game folder's access\ subfolder,
// loaded from a copy and swapped while the game runs whenever a new build lands there (hot reload):
// - 0x190a68(key): the game's localised-string lookup, every text the game shows passes through it;
// - 0x216118: the main loop's once-a-frame wait (tta_debug.cpp's tick, chained after ours);
// - the controller read (accessWrapPad): the mod may set the sticks and buttons (autowalk).
// Everything runs on the game thread; the mod's own threads (speech, the dev server) never touch game memory.
#include "tta_port.h"
#include "tta_access_api.h"
#include "tta_functions.h"

#include "bozo/libs/pad.h"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_map>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace tta
{
    void accessWrapPad(bozo::libs::PadState &pad);
    void installAccess(bozo::port::Registry &registry);

    namespace
    {
#ifdef _WIN32
        std::wstring g_dir;          // ...\game\access\ (empty: no access folder, the mod stays off)
        FILE *g_log = nullptr;
        uint8_t *g_rdram = nullptr;
        R5900Context *g_ctx = nullptr; // set while a hook runs (call_game is only valid then)
        Runtime *g_rt = nullptr;
        bozo::port::Function g_prevTick = nullptr;
        std::unordered_map<uint32_t, RecompiledFunction> g_functions;

        HMODULE g_dll = nullptr;
        access_shutdown_fn g_shutdown = nullptr;
        access_frame_fn g_frame = nullptr;
        access_string_fn g_string = nullptr;
        access_pad_fn g_pad = nullptr;
        uint32_t g_loads = 0;
        FILETIME g_loadedTime{};
        std::atomic<bool> g_reloadAsked{false};
        uint32_t g_frames = 0;
        AccessHost g_host{};

        void logLine(const char *format, ...)
        {
            if (!g_log)
                return;
            SYSTEMTIME t;
            GetLocalTime(&t);
            std::fprintf(g_log, "%02u:%02u:%02u.%03u ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
            va_list args;
            va_start(args, format);
            std::vfprintf(g_log, format, args);
            va_end(args);
            std::fputc('\n', g_log);
            std::fflush(g_log);
        }

        void hostLog(const char *line) { logLine("mod: %s", line ? line : ""); }

        int hostCallGame(uint32_t address, const uint32_t *args, int count, uint32_t *result)
        {
            if (!g_ctx || !g_rt || count < 0 || count > 8)
                return 0;
            const auto found = g_functions.find(address);
            if (found == g_functions.end())
            {
                logLine("call_game: no function at %x", address);
                return 0;
            }
            R5900Context *ctx = g_ctx;
            const R5900Context saved = *ctx;
            constexpr uint32_t kReturn = 0x216118u; // as tta_debug.cpp's callGame: only compared on return
            for (int i = 0; i < count; ++i)
                ctx->r[4 + i].ud[0] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(args[i])));
            ctx->r[31].ud[0] = kReturn;
            found->second(g_rdram, ctx, g_rt);
            const bool returned = ctx->pc == kReturn && !ctx->leaving;
            if (result)
                *result = ctx->r[2].uw[0];
            if (returned)
                *ctx = saved;
            else
                logLine("call_game: %x did not return to the hook (pc %x)", address, ctx->pc);
            return returned ? 1 : 0;
        }

        void hostRequestReload() { g_reloadAsked = true; }

        // The queued game call (request_call): one at a time.
        int g_callState = 0; // 0 none, 1 queued, 2 running, 3 done
        uint32_t g_callAddress = 0, g_callArgs[8] = {}, g_callResult = 0;
        int g_callCount = 0;

        int hostRequestCall(uint32_t address, const uint32_t *args, int count)
        {
            if (g_callState == 1 || g_callState == 2 || count < 0 || count > 8 || !g_functions.count(address))
                return 0;
            g_callAddress = address;
            g_callCount = count;
            for (int i = 0; i < count; ++i)
                g_callArgs[i] = args[i];
            g_callState = 1;
            return 1;
        }

        int hostCallState(uint32_t *result)
        {
            const int s = g_callState;
            if (s == 3)
            {
                if (result)
                    *result = g_callResult;
                g_callState = 0;
            }
            return s;
        }

        BOOL CALLBACK findWindow(HWND hwnd, LPARAM out)
        {
            DWORD pid = 0;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid == GetCurrentProcessId() && IsWindowVisible(hwnd) && !GetWindow(hwnd, GW_OWNER))
            {
                *reinterpret_cast<HWND *>(out) = hwnd;
                return FALSE;
            }
            return TRUE;
        }

        void *hostGameWindow()
        {
            HWND found = nullptr;
            EnumWindows(findWindow, reinterpret_cast<LPARAM>(&found));
            return found;
        }

        bool dllTime(FILETIME &out)
        {
            WIN32_FILE_ATTRIBUTE_DATA data;
            if (!GetFileAttributesExW((g_dir + L"access.dll").c_str(), GetFileExInfoStandard, &data))
                return false;
            out = data.ftLastWriteTime;
            return true;
        }

        void unloadDll()
        {
            if (!g_dll)
                return;
            if (g_shutdown)
                g_shutdown();
            FreeLibrary(g_dll);
            g_dll = nullptr;
            g_shutdown = nullptr;
            g_frame = nullptr;
            g_string = nullptr;
            g_pad = nullptr;
        }

        // Loads access.dll from a copy (access\loaded\access_<n>.dll) so the build can replace the original at any
        // time. prism.dll and the mod's other files stay in access\.
        void loadDll()
        {
            unloadDll();
            FILETIME time{};
            if (!dllTime(time))
            {
                if (g_loads == 0)
                    ++g_loads; // asked once: a build dropped in later still loads (the time check)
                logLine("no access.dll in the access folder: the mod is off");
                g_loadedTime = {};
                return;
            }
            const std::wstring loadedDir = g_dir + L"loaded\\";
            CreateDirectoryW(loadedDir.c_str(), nullptr);
            // Old copies: delete what is no longer loaded (a copy in use refuses, that is fine).
            WIN32_FIND_DATAW f;
            HANDLE h = FindFirstFileW((loadedDir + L"access_*.dll").c_str(), &f);
            if (h != INVALID_HANDLE_VALUE)
            {
                do
                    DeleteFileW((loadedDir + f.cFileName).c_str());
                while (FindNextFileW(h, &f));
                FindClose(h);
            }
            ++g_loads;
            const std::wstring copy = loadedDir + L"access_" + std::to_wstring(GetCurrentProcessId()) + L"_" +
                                      std::to_wstring(g_loads) + L".dll";
            if (!CopyFileW((g_dir + L"access.dll").c_str(), copy.c_str(), FALSE))
            {
                logLine("copy of access.dll failed (%lu)", GetLastError());
                return;
            }
            SetDllDirectoryW(g_dir.c_str()); // prism.dll beside access.dll
            g_dll = LoadLibraryW(copy.c_str());
            SetDllDirectoryW(nullptr);
            g_loadedTime = time;
            if (!g_dll)
            {
                logLine("LoadLibrary of access.dll failed (%lu)", GetLastError());
                return;
            }
            auto init = reinterpret_cast<access_init_fn>(GetProcAddress(g_dll, "access_init"));
            g_shutdown = reinterpret_cast<access_shutdown_fn>(GetProcAddress(g_dll, "access_shutdown"));
            g_frame = reinterpret_cast<access_frame_fn>(GetProcAddress(g_dll, "access_frame"));
            g_string = reinterpret_cast<access_string_fn>(GetProcAddress(g_dll, "access_string"));
            g_pad = reinterpret_cast<access_pad_fn>(GetProcAddress(g_dll, "access_pad"));
            g_host.loads = g_loads;
            if (!init || !init(&g_host))
            {
                logLine("access_init failed: the mod is off until the next build");
                g_shutdown = nullptr; // init failed: nothing to stop
                FreeLibrary(g_dll);
                g_dll = nullptr;
                g_frame = nullptr;
                g_string = nullptr;
                g_pad = nullptr;
                return;
            }
            logLine("access.dll loaded (load %u)", g_loads);
        }

        // Once a frame, on the game thread: reload when a new build landed (checked twice a second, and only once
        // the file is a second old, so a copy in progress is never loaded), then the mod's frame.
        void tick(uint8_t *rdram, R5900Context *ctx, Runtime *rt)
        {
            g_ctx = ctx;
            g_rt = rt;
            ++g_frames;
            // A queued call came back: the loop re-ran its jal 0x216118 right after it, v0 still the callee's (the jal's
            // delay slot is a nop at both call sites, 0x1c0150 and 0x1c36b0).
            if (g_callState == 2)
            {
                g_callResult = ctx->r[2].uw[0];
                g_callState = 3;
                logLine("game call %x returned %x", g_callAddress, g_callResult);
            }
            bool reload = g_reloadAsked.exchange(false) || g_loads == 0; // the first load on the game thread
            if (!reload && g_frames % 30 == 0)
            {
                FILETIME time{};
                if (dllTime(time) && CompareFileTime(&time, &g_loadedTime) != 0)
                {
                    FILETIME now;
                    GetSystemTimeAsFileTime(&now);
                    const uint64_t t = (uint64_t(time.dwHighDateTime) << 32) | time.dwLowDateTime,
                                   n = (uint64_t(now.dwHighDateTime) << 32) | now.dwLowDateTime;
                    reload = n > t + 10000000ull;
                }
            }
            if (reload)
            {
                logLine("reloading access.dll");
                loadDll();
            }
            if (g_frame)
                g_frame();
            g_ctx = nullptr;
            const uint32_t ra = ctx->r[31].uw[0];
            g_prevTick(rdram, ctx, rt);
            // The queued call, as the main loop's next call (only when the debug tick did not take this turn).
            if (g_callState == 1 && ctx->pc == ra)
            {
                for (int i = 0; i < g_callCount; ++i)
                    ctx->r[4 + i].ud[0] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(g_callArgs[i])));
                ctx->r[31].ud[0] = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(ra - 8u)));
                ctx->pc = g_callAddress;
                g_callState = 2;
                logLine("game call %x queued from the main loop (return to %x)", g_callAddress, ra - 8u);
            }
        }

        void stringLookup(uint8_t *rdram, R5900Context *ctx, Runtime *rt)
        {
            const uint32_t ra = ctx->r[31].uw[0], key = ctx->r[4].uw[0];
            func_0x190a68(rdram, ctx, rt);
            if (g_string)
                g_string(key, ctx->r[2].uw[0], ra);
            ctx->pc = ra;
        }

        // The controller as the game reads it, then the mod's changes (player 0 only is offered).
        class AccessPadInput final : public bozo::libs::PadInput
        {
        public:
            explicit AccessPadInput(bozo::libs::PadInput *inner) : inner_(inner) {}
            void read(uint32_t frame, int player, bozo::libs::PadInputState &out) override
            {
                if (inner_)
                    inner_->read(frame, player, out);
                else if (player == 0)
                    out.connected = true;
                if (g_pad && player == 0)
                {
                    AccessPad p{out.buttons, out.rx, out.ry, out.lx, out.ly};
                    g_pad(player, &p);
                    out.buttons = p.buttons;
                    out.rx = p.rx, out.ry = p.ry, out.lx = p.lx, out.ly = p.ly;
                }
            }
            void rumble(int player, bool small, uint8_t large) override
            {
                if (inner_)
                    inner_->rumble(player, small, large);
            }

        private:
            bozo::libs::PadInput *inner_;
        };
#endif
    }

    void accessWrapPad(bozo::libs::PadState &pad)
    {
#ifdef _WIN32
        if (g_dir.empty())
            return;
        static AccessPadInput wrapper(nullptr);
        wrapper = AccessPadInput(pad.input);
        pad.input = &wrapper;
        logLine("controller input wrapped");
#else
        (void)pad;
#endif
    }

    // Called at the end of tta::install, after installDebug (whose 0x216118 tick ours chains to).
    void installAccess(bozo::port::Registry &registry)
    {
#ifdef _WIN32
        wchar_t exe[MAX_PATH];
        const DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring dir(exe, n);
        dir = dir.substr(0, dir.find_last_of(L"\\/") + 1) + L"access\\";
        if (GetFileAttributesW(dir.c_str()) == INVALID_FILE_ATTRIBUTES)
            return; // no access folder: the port plays as released
        g_dir = dir;
        g_log = _wfopen((g_dir + L"loader.log").c_str(), L"w");
        logLine("ThirdAgeAccess loader %s %s, tta.exe 64-bit, port %s", __DATE__, __TIME__, "TLOTR_TTA_Recomp");
        for (size_t i = 0; i < tta_function_count; ++i)
            g_functions.emplace(tta_function_table[i].address, tta_function_table[i].function);
        g_host.size = sizeof(AccessHost);
        g_host.version = ACCESS_API_VERSION;
        g_host.dir = g_dir.c_str();
        g_host.log = hostLog;
        g_host.call_game = hostCallGame;
        g_host.request_reload = hostRequestReload;
        g_host.game_window = hostGameWindow;
        g_host.request_call = hostRequestCall;
        g_host.call_state = hostCallState;
        g_prevTick = registry.find(0x216118);
        if (!g_prevTick)
            g_prevTick = func_0x216118;
        registry.registerFunction(0x216118, tick);
        registry.registerFunction(0x190a68, stringLookup);
        logLine("hooks: tick 0x216118 (chained), string lookup 0x190a68; %zu game functions callable", g_functions.size());
#else
        (void)registry;
#endif
    }

    // The RAM pointer is known only once the dispatcher exists: tta_main.cpp calls this right after install.
    void accessSetRam(uint8_t *rdram)
    {
#ifdef _WIN32
        if (g_dir.empty())
            return;
        g_rdram = rdram;
        g_host.rdram = rdram; // access.dll loads at the first tick, on the game thread
#else
        (void)rdram;
#endif
    }
}
