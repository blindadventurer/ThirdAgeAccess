// pcsx2_host.exe: runs the same access.dll as the port, against The Third Age (US disc) in PCSX2 2.x.
//
// The port's loader gives access.dll the PS2 memory, a folder, and calls it once a frame (tta_access_api.h). This host
// does the same from outside the emulator: it finds PCSX2's exported EEmem (the host address of the 32 MB EE RAM),
// mirrors it into a local buffer about 30 times a second (ReadProcessMemory), calls access_frame, and plays the
// stick and buttons the mod asks for. Input, first that works: our xinput1_3.dll inside PCSX2 (padshare.h; XInput-0
// bindings, a smooth stick, seen by no other program), else keys posted to the PCSX2 window (8 directions), or with
// PCSX2_HOST_INPUT=vigem a ViGEm virtual pad (seen by the whole computer). Proven 2026-11-29: the US disc in PCSX2
// keeps the port's addresses (NOTEBOOK).
//
//   pcsx2_host.exe <pcsx2-qt.exe path> <access folder>                  attach to a PCSX2 started by hand (dev)
//   pcsx2_host.exe --launch <pcsx2-qt.exe path> <access folder> [args]  start PCSX2 with args (the player's shortcut:
//                                                                       -batch -fastboot -- ISO) and quit with it
// One host per access folder (a second start does nothing). Built as a window-less program (-mwindows).
// The access folder holds access.dll, prism.dll and the logs (as game\access\ in the port). A new access.dll there is
// loaded again while the game runs (hot reload). Not offered to the mod: request_call / call_game (no calls into the
// emulated game), the string-lookup hook (access_string). Writes go through write_mem (teleport).
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>

#include "../../port_mod/runtime/tta_access_api.h"
#include "padshare.h"

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <thread>
#include <atomic>
#include <vector>

namespace
{
    constexpr size_t kRamSize = 32u << 20;

    FILE *g_log = nullptr;
    void hostLog(const char *line)
    {
        SYSTEMTIME t;
        GetLocalTime(&t);
        if (g_log)
        {
            std::fprintf(g_log, "%02u:%02u:%02u.%03u %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, line);
            std::fflush(g_log);
        }
    }
    void hostLogf(const char *fmt, ...)
    {
        char b[1024];
        va_list a;
        va_start(a, fmt);
        std::vsnprintf(b, sizeof b, fmt, a);
        va_end(a);
        hostLog(b);
    }

    // ---- PCSX2 ----
    DWORD findProcess(const std::wstring &exePath)
    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W pe{sizeof pe};
        DWORD found = 0;
        for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe))
        {
            if (_wcsicmp(pe.szExeFile, L"pcsx2-qt.exe") != 0)
                continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            wchar_t path[MAX_PATH];
            DWORD n = MAX_PATH;
            if (h && QueryFullProcessImageNameW(h, 0, path, &n) && _wcsicmp(path, exePath.c_str()) == 0)
                found = pe.th32ProcessID;
            if (h)
                CloseHandle(h);
        }
        CloseHandle(snap);
        return found;
    }

    // The value of the exported variable EEmem (uptr) inside the PCSX2 process: read the module's export table there.
    uint64_t findEEmem(HANDLE proc)
    {
        HMODULE mods[1];
        DWORD need = 0;
        if (!EnumProcessModulesEx(proc, mods, sizeof mods, &need, LIST_MODULES_64BIT))
            return 0;
        const uint8_t *base = reinterpret_cast<const uint8_t *>(mods[0]);
        auto rd = [&](uint64_t off, void *out, size_t n) { SIZE_T got = 0; return ReadProcessMemory(proc, base + off, out, n, &got) && got == n; };
        IMAGE_DOS_HEADER dos;
        IMAGE_NT_HEADERS64 nt;
        if (!rd(0, &dos, sizeof dos) || !rd(dos.e_lfanew, &nt, sizeof nt))
            return 0;
        const auto &dirent = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        IMAGE_EXPORT_DIRECTORY ex;
        if (!dirent.VirtualAddress || !rd(dirent.VirtualAddress, &ex, sizeof ex))
            return 0;
        std::vector<uint32_t> names(ex.NumberOfNames), funcs(ex.NumberOfFunctions);
        std::vector<uint16_t> ords(ex.NumberOfNames);
        rd(ex.AddressOfNames, names.data(), names.size() * 4);
        rd(ex.AddressOfNameOrdinals, ords.data(), ords.size() * 2);
        rd(ex.AddressOfFunctions, funcs.data(), funcs.size() * 4);
        for (size_t i = 0; i < names.size(); ++i)
        {
            char nm[16] = {};
            rd(names[i], nm, sizeof nm - 1);
            if (std::strcmp(nm, "EEmem") == 0)
            {
                uint64_t value = 0;
                rd(funcs[ords[i]], &value, sizeof value);
                return value;
            }
        }
        return 0;
    }

    HWND g_window = nullptr;
    DWORD g_pid = 0;
    BOOL CALLBACK findWindow(HWND w, LPARAM)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == g_pid && IsWindowVisible(w) && GetWindow(w, GW_OWNER) == nullptr)
        {
            g_window = w;
            return FALSE;
        }
        return TRUE;
    }
    void *gameWindow()
    {
        if (!g_window || !IsWindow(g_window))
        {
            g_window = nullptr;
            EnumWindows(findWindow, 0);
        }
        return g_window;
    }

    // ---- ViGEm (ViGEmClient.dll's C API, loaded at run time) ----
    struct XusbReport
    {
        USHORT wButtons;
        BYTE bLeftTrigger, bRightTrigger;
        SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
    };
    using vigem_alloc_t = void *(*)();
    using vigem_connect_t = DWORD (*)(void *);
    using vigem_target_x360_alloc_t = void *(*)();
    using vigem_target_add_t = DWORD (*)(void *, void *);
    using vigem_target_x360_update_t = DWORD (*)(void *, void *, XusbReport);
    struct Vigem
    {
        void *client = nullptr, *pad = nullptr;
        vigem_target_x360_update_t update = nullptr;
        bool start(const std::wstring &dll)
        {
            HMODULE m = LoadLibraryW(dll.c_str());
            if (!m)
                return false;
            auto alloc = reinterpret_cast<vigem_alloc_t>(GetProcAddress(m, "vigem_alloc"));
            auto connect = reinterpret_cast<vigem_connect_t>(GetProcAddress(m, "vigem_connect"));
            auto x360 = reinterpret_cast<vigem_target_x360_alloc_t>(GetProcAddress(m, "vigem_target_x360_alloc"));
            auto add = reinterpret_cast<vigem_target_add_t>(GetProcAddress(m, "vigem_target_add"));
            update = reinterpret_cast<vigem_target_x360_update_t>(GetProcAddress(m, "vigem_target_x360_update"));
            if (!alloc || !connect || !x360 || !add || !update)
                return false;
            client = alloc();
            if (connect(client) != 0x20000000) // VIGEM_ERROR_NONE
                return false;
            pad = x360();
            return add(client, pad) == 0x20000000;
        }
        // AccessPad -> Xbox 360 report: PCSX2's Pad1 SDL-0 bindings (Cross = A / FaceSouth, Circle = B, Square = X,
        // Triangle = Y, L1/R1 shoulders, L2/R2 triggers, Start, Back = Select, d-pad, sticks).
        void send(const AccessPad &p)
        {
            if (!pad)
                return;
            XusbReport r{};
            const struct
            {
                int bit;
                USHORT x;
            } map[] = {{0, 0x0020}, {1, 0x0040}, {2, 0x0080}, {3, 0x0010}, {4, 0x0001}, {5, 0x0008}, {6, 0x0002},
                       {7, 0x0004}, {10, 0x0100}, {11, 0x0200}, {12, 0x8000}, {13, 0x2000}, {14, 0x1000}, {15, 0x4000}};
            for (const auto &m : map)
                if (p.buttons & (1u << m.bit))
                    r.wButtons |= m.x;
            r.bLeftTrigger = (p.buttons & (1u << 8)) ? 255 : 0;
            r.bRightTrigger = (p.buttons & (1u << 9)) ? 255 : 0;
            auto axis = [](uint8_t v, bool invert)
            {
                int s = (static_cast<int>(v) - 128) * 258;
                s = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
                return static_cast<SHORT>(invert ? (s == -32768 ? 32767 : -s) : s);
            };
            r.sThumbLX = axis(p.lx, false), r.sThumbLY = axis(p.ly, true);
            r.sThumbRX = axis(p.rx, false), r.sThumbRY = axis(p.ry, true);
            update(client, pad, r);
        }
    };

    // ---- keys posted to PCSX2's own display window (default; PCSX2_HOST_INPUT=vigem for the virtual pad) ----
    // The virtual Xbox pad is a real device for the whole computer: Steam Input's desktop layout turned it into mouse
    // and keys in the player's other programs, and the player's own PCSX2 read it too (2026-11-29 15:20). Keys posted
    // to one window reach that window only. PCSX2's keyboard bindings (both copies): arrows, I/L/K/J = Triangle/
    // Circle/Cross/Square, Return = Start, Backspace = Select, Q/E = L1/R1, 1/3 = L2/R2, 2/4 = L3/R3, W/A/S/D = the
    // left stick (eight directions). Letters need the window's US layout (PCSX2 binds by the Qt key).
    struct Keys
    {
        bool pressed[256] = {};
        HWND target = nullptr;
        static BOOL CALLBACK biggestChild(HWND h, LPARAM lp)
        {
            auto *best = reinterpret_cast<std::pair<long, HWND> *>(lp);
            RECT r{};
            if (IsWindowVisible(h) && GetClientRect(h, &r) && r.right * r.bottom > best->first)
                *best = {r.right * r.bottom, h};
            return TRUE;
        }
        void post(UINT vk, bool down)
        {
            const UINT scan = MapVirtualKeyW(vk, 0);
            const LPARAM ext = (vk >= VK_LEFT && vk <= VK_DOWN) ? (1 << 24) : 0;
            PostMessageW(target, down ? WM_KEYDOWN : WM_KEYUP, vk,
                         1 | (static_cast<LPARAM>(scan) << 16) | ext | (down ? 0 : (3LL << 30)));
        }
        void send(const AccessPad &p, HWND main)
        {
            if (!main)
                return;
            std::pair<long, HWND> best{0, main};
            EnumChildWindows(main, biggestChild, reinterpret_cast<LPARAM>(&best));
            if (best.second != target)
            {
                target = best.second;
                const HKL us = LoadKeyboardLayoutW(L"00000409", 0);
                PostMessageW(target, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(us));
                std::memset(pressed, 0, sizeof pressed);
            }
            bool want[256] = {};
            const struct
            {
                int bit;
                UINT vk;
            } map[] = {{0, VK_BACK}, {1, '2'}, {2, '4'}, {3, VK_RETURN}, {4, VK_UP}, {5, VK_RIGHT}, {6, VK_DOWN},
                       {7, VK_LEFT}, {8, '1'}, {9, '3'}, {10, 'Q'}, {11, 'E'}, {12, 'I'}, {13, 'L'}, {14, 'K'},
                       {15, 'J'}};
            for (const auto &m : map)
                if (p.buttons & (1u << m.bit))
                    want[m.vk] = true;
            if (p.lx < 80)
                want['A'] = true;
            if (p.lx > 176)
                want['D'] = true;
            if (p.ly < 80)
                want['W'] = true;
            if (p.ly > 176)
                want['S'] = true;
            bool any = false;
            for (int vk = 0; vk < 256; ++vk)
                any = any || (want[vk] && !pressed[vk]);
            if (any)
            {
                // the US layout again before each new press: the window went back to Russian and K/L/I stopped
                // arriving (16:05, a quest banner stayed 4 minutes)
                static const HKL us = LoadKeyboardLayoutW(L"00000409", 0);
                PostMessageW(target, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(us));
            }
            for (int vk = 0; vk < 256; ++vk)
                if (want[vk] != pressed[vk])
                {
                    post(static_cast<UINT>(vk), want[vk]);
                    pressed[vk] = want[vk];
                }
        }
    };

    // ---- our xinput1_3.dll inside PCSX2 (padshare.h) ----
    struct XPad
    {
        HANDLE map = nullptr;
        ThirdAgePadShare *s = nullptr;
        DWORD pid = 0;
        uint32_t lastReads = 0;
        DWORD lastReadTick = 0;
        bool open(DWORD forPid)
        {
            if (s && pid == forPid)
                return true;
            close();
            wchar_t name[64];
            std::swprintf(name, 64, L"Local\\ThirdAgeAccessPad_%lu", forPid);
            map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(ThirdAgePadShare), name);
            if (!map)
                return false;
            s = static_cast<ThirdAgePadShare *>(MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(ThirdAgePadShare)));
            if (!s)
                return close(), false;
            std::memset(s, 0, sizeof *s);
            s->version = THIRDAGE_PAD_VERSION;
            s->magic = THIRDAGE_PAD_MAGIC;
            pid = forPid, lastReads = 0, lastReadTick = 0;
            return true;
        }
        void close()
        {
            if (s)
                UnmapViewOfFile(s);
            if (map)
                CloseHandle(map);
            s = nullptr, map = nullptr, pid = 0;
        }
        // PCSX2 read pad 0 through our DLL within the last 3 seconds
        bool alive()
        {
            if (!s)
                return false;
            const DWORD now = GetTickCount();
            if (s->reads != lastReads)
                lastReads = s->reads, lastReadTick = now;
            return lastReadTick && now - lastReadTick < 3000;
        }
        void send(const AccessPad &p)
        {
            if (!s)
                return;
            const struct
            {
                int bit;
                uint16_t x;
            } bits[] = {{0, 0x0020}, {1, 0x0040}, {2, 0x0080}, {3, 0x0010}, {4, 0x0001}, {5, 0x0008}, {6, 0x0002},
                        {7, 0x0004}, {10, 0x0100}, {11, 0x0200}, {12, 0x8000}, {13, 0x2000}, {14, 0x1000}, {15, 0x4000}};
            uint16_t b = 0;
            for (const auto &m : bits)
                if (p.buttons & (1u << m.bit))
                    b |= m.x;
            auto axis = [](uint8_t v, bool invert)
            {
                int a = (static_cast<int>(v) - 128) * 258;
                a = a > 32767 ? 32767 : a < -32768 ? -32768 : a;
                return static_cast<int16_t>(invert ? (a == -32768 ? 32767 : -a) : a);
            };
            s->seq = s->seq + 1; // odd: writing
            MemoryBarrier();
            s->buttons = b;
            s->leftTrigger = (p.buttons & (1u << 8)) ? 255 : 0;
            s->rightTrigger = (p.buttons & (1u << 9)) ? 255 : 0;
            s->lx = axis(p.lx, false), s->ly = axis(p.ly, true);
            s->rx = axis(p.rx, false), s->ry = axis(p.ry, true);
            s->drive = (p.lx != 0x80 || p.ly != 0x80 || p.rx != 0x80 || p.ry != 0x80) ? 1u : 0u;
            s->hostTick = GetTickCount();
            MemoryBarrier();
            s->seq = s->seq + 1;
        }
    };

    // ---- writes into the emulated memory (teleport: the hero position copy) ----
    HANDLE g_proc = nullptr;
    uint64_t g_eemem = 0;
    uint8_t *g_mirror = nullptr;
    int writeMem(uint32_t address, const void *data, uint32_t count)
    {
        const uint32_t a = address & 0x1ffffffu;
        if (!g_proc || !g_eemem || a + count > kRamSize)
            return 0;
        SIZE_T done = 0;
        const BOOL ok = WriteProcessMemory(g_proc, reinterpret_cast<void *>(g_eemem + a), data, count, &done);
        if (ok && done == count && g_mirror)
            std::memcpy(g_mirror + a, data, count);
        return ok && done == count;
    }

    // ---- bug savestates (Ctrl+Delete in the mod): PINE "save state" into slot 50, then a copy in <access>bugs\ ----
    // PINE (PCSX2 2.8.2, EnablePINE in PCSX2.ini, TCP 127.0.0.1:PINESlot): request = u32 size (with itself), u8 op,
    // args; reply = u32 size, u8 result. Op 9 = save state, arg u8 slot (companion\pine.py, proven on the dev copy).
    std::wstring g_exeDir, g_accessDir;
    std::atomic<bool> g_saving{false};
    constexpr int kBugSlot = 50;

    int pinePort()
    {
        FILE *f = _wfopen((g_exeDir + L"inis\\PCSX2.ini").c_str(), L"r");
        int port = 28011;
        if (!f)
            return port;
        char line[512];
        while (std::fgets(line, sizeof line, f))
            if (std::strncmp(line, "PINESlot", 8) == 0)
                if (const char *eq = std::strchr(line, '='))
                    port = std::atoi(eq + 1);
        std::fclose(f);
        return port;
    }

    bool pineSaveState(int slot)
    {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        SOCKET so = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (so == INVALID_SOCKET)
            return false;
        DWORD tmo = 5000;
        setsockopt(so, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&tmo), sizeof tmo);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(static_cast<u_short>(pinePort()));
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        bool ok = connect(so, reinterpret_cast<sockaddr *>(&a), sizeof a) == 0;
        if (ok)
        {
            const uint8_t req[6] = {6, 0, 0, 0, 9, static_cast<uint8_t>(slot)};
            ok = send(so, reinterpret_cast<const char *>(req), 6, 0) == 6;
            uint8_t rep[5] = {};
            int got = 0;
            while (ok && got < 5)
            {
                const int n = recv(so, reinterpret_cast<char *>(rep) + got, 5 - got, 0);
                ok = n > 0;
                got += n > 0 ? n : 0;
            }
            ok = ok && rep[4] == 0;
        }
        closesocket(so);
        return ok;
    }

    // the newest "<serial> (<crc>).50.p2s" in PCSX2's sstates folder, written after `since`
    std::wstring newestBugSlotFile(const FILETIME &since, ULONGLONG *size)
    {
        WIN32_FIND_DATAW fd;
        wchar_t pattern[32];
        std::swprintf(pattern, 32, L"*.%02d.p2s", kBugSlot);
        HANDLE h = FindFirstFileW((g_exeDir + L"sstates\\" + pattern).c_str(), &fd);
        std::wstring best;
        FILETIME bestTime = since;
        if (h == INVALID_HANDLE_VALUE)
            return best;
        do
            if (CompareFileTime(&fd.ftLastWriteTime, &bestTime) > 0)
            {
                bestTime = fd.ftLastWriteTime, best = g_exeDir + L"sstates\\" + fd.cFileName;
                *size = (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
            }
        while (FindNextFileW(h, &fd));
        FindClose(h);
        return best;
    }

    int saveStateForBug(const char *name)
    {
        if (g_saving.exchange(true))
            return 0;
        std::string n = name ? name : "bug";
        std::thread([n] {
            FILETIME since;
            GetSystemTimeAsFileTime(&since);
            if (!pineSaveState(kBugSlot))
            {
                hostLogf("bug savestate %s: PINE save failed (EnablePINE / PINESlot in PCSX2.ini?)", n.c_str());
                g_saving = false;
                return;
            }
            // PCSX2 compresses the state in the background: wait for the file to appear and stop growing
            std::wstring file;
            ULONGLONG size = 0, last = ~0ull;
            for (int i = 0; i < 100; ++i)
            {
                Sleep(300);
                ULONGLONG sz = 0;
                const std::wstring f = newestBugSlotFile(since, &sz);
                if (!f.empty() && sz > 0 && sz == last)
                {
                    file = f, size = sz;
                    break;
                }
                last = f.empty() ? ~0ull : sz;
            }
            if (file.empty())
            {
                hostLogf("bug savestate %s: no state file appeared", n.c_str());
                g_saving = false;
                return;
            }
            CreateDirectoryW((g_accessDir + L"bugs").c_str(), nullptr);
            const std::wstring out = g_accessDir + L"bugs\\" + std::wstring(n.begin(), n.end()) + L".p2s";
            const bool ok = CopyFileW(file.c_str(), out.c_str(), FALSE);
            hostLogf("bug savestate %s: %s (%llu bytes)", n.c_str(), ok ? "saved in bugs" : "copy failed", size);
            g_saving = false;
        }).detach();
        return 1;
    }

    // ---- access.dll ----
    struct Mod
    {
        HMODULE dll = nullptr;
        access_init_fn init = nullptr;
        access_shutdown_fn shutdown = nullptr;
        access_frame_fn frame = nullptr;
        access_pad_fn pad = nullptr;
        FILETIME stamp{};
    };
    bool g_reload = false;
    void requestReload() { g_reload = true; }

    FILETIME writeTime(const std::wstring &f)
    {
        WIN32_FILE_ATTRIBUTE_DATA a{};
        GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a);
        return a.ftLastWriteTime;
    }
}

int wmain(int argc, wchar_t **argv)
{
    const bool launch = argc > 1 && std::wcscmp(argv[1], L"--launch") == 0;
    const int first = launch ? 2 : 1;
    if (argc < first + 2)
    {
        std::fwprintf(stderr, L"usage: pcsx2_host [--launch] <pcsx2-qt.exe path> <access folder> [pcsx2 args]\n");
        return 2;
    }
    const std::wstring exe = argv[first];
    std::wstring dir = argv[first + 1];
    if (dir.back() != L'\\')
        dir += L'\\';

    // one host per access folder
    std::wstring mutexName = L"Local\\ThirdAgeAccessHost_";
    for (wchar_t c : dir)
        mutexName += (c == L'\\' || c == L':' || c == L' ') ? L'_' : c;
    CreateMutexW(nullptr, TRUE, mutexName.c_str());
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;

    CreateDirectoryW((dir + L"loaded").c_str(), nullptr);
    g_log = _wfopen((dir + L"host.log").c_str(), L"a");
    hostLog(launch ? "pcsx2_host start (launch)" : "pcsx2_host start");

    HANDLE launched = nullptr;
    if (launch)
    {
        std::wstring cmd = L"\"" + exe + L"\"";
        for (int i = first + 2; i < argc; ++i)
        {
            const std::wstring a = argv[i];
            cmd += (a.find(L' ') != std::wstring::npos) ? L" \"" + a + L"\"" : L" " + a;
        }
        const std::wstring cwd = exe.substr(0, exe.find_last_of(L'\\'));
        STARTUPINFOW si{};
        si.cb = sizeof si;
        PROCESS_INFORMATION pi{};
        if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, cwd.c_str(), &si, &pi))
        {
            hostLogf("cannot start PCSX2 (error %lu)", GetLastError());
            return 1;
        }
        CloseHandle(pi.hThread);
        launched = pi.hProcess;
        hostLogf("started PCSX2, pid %lu", pi.dwProcessId);
    }

    static std::vector<uint8_t> mirror(kRamSize);
    AccessHost host{};
    host.size = sizeof host;
    host.version = ACCESS_API_VERSION;
    host.rdram = mirror.data();
    host.dir = dir.c_str();
    host.log = hostLog;
    host.request_reload = requestReload;
    host.game_window = gameWindow;
    host.write_mem = writeMem;
    host.save_state = saveStateForBug;
    g_exeDir = exe.substr(0, exe.find_last_of(L'\\') + 1);
    g_accessDir = dir;
    g_mirror = mirror.data();

    Vigem vigem;
    Keys keys;
    XPad xpad;
    bool xpadLogged = false, keysLogged = false;
    wchar_t inputMode[16] = {};
    GetEnvironmentVariableW(L"PCSX2_HOST_INPUT", inputMode, 16);
    // keys by default (no device the rest of the computer sees); the virtual pad only with PCSX2_HOST_INPUT=vigem
    const bool useKeys = std::wcscmp(inputMode, L"vigem") != 0;
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring here = self;
    here = here.substr(0, here.find_last_of(L'\\') + 1);
    if (useKeys)
        hostLog("input: our xinput1_3.dll in PCSX2 when it reads pad 0, else keys posted to the PCSX2 window");
    else if (!vigem.start(here + L"ViGEmClient.dll"))
        hostLog("ViGEm: no virtual pad (ViGEmBus driver or ViGEmClient.dll missing): the mod cannot walk the hero");
    else
        hostLog("ViGEm: virtual Xbox 360 pad connected (PCSX2 sees it as an SDL controller)");

    Mod mod;
    HANDLE proc = nullptr;
    uint64_t eemem = 0;
    uint32_t loads = 0;
    DWORD lastCheck = 0;
    for (;;)
    {
        if (launched && WaitForSingleObject(launched, 0) == WAIT_OBJECT_0)
        {
            hostLog("PCSX2 closed: host stops");
            if (mod.shutdown)
                mod.shutdown();
            if (mod.dll)
                FreeLibrary(mod.dll);
            if (g_log)
                std::fclose(g_log);
            return 0;
        }
        if (!proc)
        {
            g_pid = findProcess(exe);
            if (g_pid)
                proc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
                                   FALSE, g_pid);
            eemem = proc ? findEEmem(proc) : 0;
            if (!proc || !eemem)
            {
                if (proc)
                    CloseHandle(proc), proc = nullptr;
                Sleep(1000);
                continue;
            }
            hostLogf("PCSX2 pid %lu, EEmem at %llx", g_pid, static_cast<unsigned long long>(eemem));
            if (useKeys && !xpad.open(g_pid))
                hostLogf("XInput pad share not created (error %lu)", GetLastError());
            g_proc = proc, g_eemem = eemem;
        }
        SIZE_T got = 0;
        if (!ReadProcessMemory(proc, reinterpret_cast<void *>(eemem), mirror.data(), kRamSize, &got) || got != kRamSize)
        {
            hostLog("PCSX2 gone");
            CloseHandle(proc), proc = nullptr;
            g_proc = nullptr, g_eemem = 0;
            Sleep(1000);
            continue;
        }
        // load or reload access.dll (a copy, so the build can replace the file)
        const std::wstring src = dir + L"access.dll";
        const DWORD now = GetTickCount();
        if (now - lastCheck > 1000 || !mod.dll || g_reload)
        {
            lastCheck = now;
            const FILETIME t = writeTime(src);
            if (!mod.dll || g_reload || CompareFileTime(&t, &mod.stamp) != 0)
            {
                if (mod.dll)
                {
                    hostLog("reloading access.dll");
                    if (mod.shutdown)
                        mod.shutdown();
                    FreeLibrary(mod.dll);
                    mod = {};
                }
                g_reload = false;
                ++loads;
                wchar_t copy[64];
                std::swprintf(copy, 64, L"loaded\\access_%u.dll", loads);
                CopyFileW(src.c_str(), (dir + copy).c_str(), FALSE);
                mod.dll = LoadLibraryW((dir + copy).c_str());
                mod.stamp = t;
                if (mod.dll)
                {
                    mod.init = reinterpret_cast<access_init_fn>(GetProcAddress(mod.dll, "access_init"));
                    mod.shutdown = reinterpret_cast<access_shutdown_fn>(GetProcAddress(mod.dll, "access_shutdown"));
                    mod.frame = reinterpret_cast<access_frame_fn>(GetProcAddress(mod.dll, "access_frame"));
                    mod.pad = reinterpret_cast<access_pad_fn>(GetProcAddress(mod.dll, "access_pad"));
                    host.loads = loads;
                    if (!mod.init || !mod.init(&host))
                    {
                        hostLog("access.dll refused to start");
                        FreeLibrary(mod.dll);
                        mod = {};
                    }
                    else
                        hostLogf("access.dll loaded (load %u)", loads);
                }
                else
                    hostLog("cannot load access.dll");
            }
        }
        if (mod.frame)
            mod.frame();
        if (mod.pad)
        {
            AccessPad p{0, 0x80, 0x80, 0x80, 0x80};
            mod.pad(0, &p);
            if (useKeys && xpad.alive())
            {
                if (!xpadLogged)
                    hostLogf("input: PCSX2 reads our XInput pad 0 (real pad on slot 0: %s)", xpad.s->realPad ? "yes" : "no");
                xpadLogged = true, keysLogged = false;
                xpad.send(p);
                keys.send(AccessPad{0, 0x80, 0x80, 0x80, 0x80}, static_cast<HWND>(gameWindow())); // let go of any held key
            }
            else if (useKeys)
            {
                if (!keysLogged)
                    hostLog("input: keys posted to the PCSX2 window (our XInput pad is not read)");
                keysLogged = true, xpadLogged = false;
                xpad.send(p); // keeps the share fresh: PCSX2 may start reading it any moment
                keys.send(p, static_cast<HWND>(gameWindow()));
            }
            else
                vigem.send(p);
        }
        Sleep(30); // about 30 mirrors a second (one copy of 32 MB takes 15-30 ms)
    }
}
