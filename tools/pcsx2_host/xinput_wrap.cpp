// xinput1_3.dll for PCSX2 (placed next to pcsx2-qt.exe): forwards every call to the system's xinput1_4.dll and lays
// the mod's pad (padshare.h, written by pcsx2_host.exe) over XInput pad 0. Pad 0 always answers as connected, so
// PCSX2's XInput-0 bindings work without a real pad; a real pad on slot 0 passes through untouched while the mod
// does not drive. Same idea as the XInputGetState hook of the Middle-earth mods, but PCSX2 loads this file itself.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <cstdio>
#include <cwchar>
#include <cstring>

#include "padshare.h"

namespace
{
    using GetStateFn = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);
    using SetStateFn = DWORD(WINAPI *)(DWORD, XINPUT_VIBRATION *);
    using GetCapsFn = DWORD(WINAPI *)(DWORD, DWORD, XINPUT_CAPABILITIES *);
    using EnableFn = void(WINAPI *)(BOOL);
    using BatteryFn = DWORD(WINAPI *)(DWORD, BYTE, XINPUT_BATTERY_INFORMATION *);
    using KeystrokeFn = DWORD(WINAPI *)(DWORD, DWORD, PXINPUT_KEYSTROKE);
    using GuidsFn = DWORD(WINAPI *)(DWORD, GUID *, GUID *);

    HMODULE g_real = nullptr;
    GetStateFn g_getState = nullptr, g_getStateEx = nullptr;
    SetStateFn g_setState = nullptr;
    GetCapsFn g_getCaps = nullptr;
    EnableFn g_enable = nullptr;
    BatteryFn g_battery = nullptr;
    KeystrokeFn g_keystroke = nullptr;
    GuidsFn g_guids = nullptr;

    void loadReal()
    {
        if (g_real)
            return;
        g_real = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!g_real)
            g_real = LoadLibraryExW(L"xinput9_1_0.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!g_real)
            return;
        g_getState = reinterpret_cast<GetStateFn>(GetProcAddress(g_real, "XInputGetState"));
        g_getStateEx = reinterpret_cast<GetStateFn>(GetProcAddress(g_real, reinterpret_cast<LPCSTR>(100)));
        g_setState = reinterpret_cast<SetStateFn>(GetProcAddress(g_real, "XInputSetState"));
        g_getCaps = reinterpret_cast<GetCapsFn>(GetProcAddress(g_real, "XInputGetCapabilities"));
        g_enable = reinterpret_cast<EnableFn>(GetProcAddress(g_real, "XInputEnable"));
        g_battery = reinterpret_cast<BatteryFn>(GetProcAddress(g_real, "XInputGetBatteryInformation"));
        g_keystroke = reinterpret_cast<KeystrokeFn>(GetProcAddress(g_real, "XInputGetKeystroke"));
        g_guids = reinterpret_cast<GuidsFn>(GetProcAddress(g_real, "XInputGetDSoundAudioDeviceGuids"));
    }

    ThirdAgePadShare *g_share = nullptr;
    DWORD g_lastOpenTry = 0;
    ThirdAgePadShare *share()
    {
        if (g_share)
            return g_share;
        const DWORD now = GetTickCount();
        if (g_lastOpenTry && now - g_lastOpenTry < 1000)
            return nullptr;
        g_lastOpenTry = now ? now : 1;
        wchar_t name[64];
        std::swprintf(name, 64, L"Local\\ThirdAgeAccessPad_%lu", GetCurrentProcessId());
        HANDLE h = OpenFileMappingW(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, name);
        if (!h)
            return nullptr;
        auto *p = static_cast<ThirdAgePadShare *>(MapViewOfFile(h, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof(ThirdAgePadShare)));
        CloseHandle(h);
        if (p && (p->magic != THIRDAGE_PAD_MAGIC || p->version != THIRDAGE_PAD_VERSION))
        {
            UnmapViewOfFile(p);
            p = nullptr;
        }
        g_share = p;
        return g_share;
    }

    // The last pad 0 state handed out: PCSX2 skips a state whose packet number did not change
    // (XInputSource::CheckForStateChanges), so ours counts its own changes.
    XINPUT_GAMEPAD g_last{};
    DWORD g_packet = 1;

    DWORD pad0(GetStateFn real, XINPUT_STATE *out)
    {
        XINPUT_STATE st{};
        const DWORD r = real ? real(0, &st) : ERROR_DEVICE_NOT_CONNECTED;
        const bool realPad = r == ERROR_SUCCESS;
        if (!realPad)
            st = {};
        if (ThirdAgePadShare *s = share())
        {
            s->reads = s->reads + 1;
            s->realPad = realPad ? 1u : 0u;
            ThirdAgePadShare c;
            uint32_t a, b;
            int tries = 0;
            do
            {
                a = s->seq;
                std::memcpy(&c, s, sizeof c);
                b = s->seq;
            } while ((a != b || (a & 1u)) && ++tries < 8);
            if (a == b && !(a & 1u) && GetTickCount() - c.hostTick > 3000)
            {
                // host gone (or restarted with a new share): drop this view and look for the share again
                UnmapViewOfFile(g_share);
                g_share = nullptr;
            }
            else if (a == b && !(a & 1u) && GetTickCount() - c.hostTick < 500)
            {
                st.Gamepad.wButtons |= c.buttons;
                if (c.leftTrigger)
                    st.Gamepad.bLeftTrigger = c.leftTrigger;
                if (c.rightTrigger)
                    st.Gamepad.bRightTrigger = c.rightTrigger;
                if (c.drive)
                {
                    st.Gamepad.sThumbLX = c.lx, st.Gamepad.sThumbLY = c.ly;
                    st.Gamepad.sThumbRX = c.rx, st.Gamepad.sThumbRY = c.ry;
                }
            }
        }
        if (std::memcmp(&st.Gamepad, &g_last, sizeof g_last) != 0)
        {
            g_last = st.Gamepad;
            ++g_packet;
        }
        st.dwPacketNumber = g_packet;
        *out = st;
        return ERROR_SUCCESS; // pad 0 is always there
    }
}

extern "C"
{
    __declspec(dllexport) DWORD WINAPI XInputGetState(DWORD i, XINPUT_STATE *s)
    {
        loadReal();
        if (!s)
            return ERROR_BAD_ARGUMENTS;
        if (i == 0)
            return pad0(g_getState, s);
        return g_getState ? g_getState(i, s) : ERROR_DEVICE_NOT_CONNECTED;
    }

    // ordinal 100: the hidden XInputGetStateEx (adds the guide button); PCSX2 asks for it first
    __declspec(dllexport) DWORD WINAPI XInputGetStateEx(DWORD i, XINPUT_STATE *s)
    {
        loadReal();
        if (!s)
            return ERROR_BAD_ARGUMENTS;
        GetStateFn f = g_getStateEx ? g_getStateEx : g_getState;
        if (i == 0)
            return pad0(f, s);
        return f ? f(i, s) : ERROR_DEVICE_NOT_CONNECTED;
    }

    __declspec(dllexport) DWORD WINAPI XInputSetState(DWORD i, XINPUT_VIBRATION *v)
    {
        loadReal();
        const DWORD r = g_setState ? g_setState(i, v) : ERROR_DEVICE_NOT_CONNECTED;
        return (i == 0 && r == ERROR_DEVICE_NOT_CONNECTED) ? ERROR_SUCCESS : r;
    }

    __declspec(dllexport) DWORD WINAPI XInputGetCapabilities(DWORD i, DWORD flags, XINPUT_CAPABILITIES *c)
    {
        loadReal();
        const DWORD r = g_getCaps ? g_getCaps(i, flags, c) : ERROR_DEVICE_NOT_CONNECTED;
        if (i == 0 && r != ERROR_SUCCESS && c)
        {
            std::memset(c, 0, sizeof *c);
            c->Type = XINPUT_DEVTYPE_GAMEPAD;
            c->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
            c->Gamepad.wButtons = 0xF3FF;
            c->Gamepad.bLeftTrigger = c->Gamepad.bRightTrigger = 0xFF;
            c->Gamepad.sThumbLX = c->Gamepad.sThumbLY = c->Gamepad.sThumbRX = c->Gamepad.sThumbRY = static_cast<SHORT>(0xFFC0);
            return ERROR_SUCCESS; // no motors: PCSX2 sends no rumble to a pad that is not there
        }
        return r;
    }

    __declspec(dllexport) void WINAPI XInputEnable(BOOL on)
    {
        loadReal();
        if (g_enable)
            g_enable(on);
    }

    __declspec(dllexport) DWORD WINAPI XInputGetBatteryInformation(DWORD i, BYTE type, XINPUT_BATTERY_INFORMATION *b)
    {
        loadReal();
        return g_battery ? g_battery(i, type, b) : ERROR_DEVICE_NOT_CONNECTED;
    }

    __declspec(dllexport) DWORD WINAPI XInputGetKeystroke(DWORD i, DWORD reserved, PXINPUT_KEYSTROKE k)
    {
        loadReal();
        return g_keystroke ? g_keystroke(i, reserved, k) : ERROR_EMPTY;
    }

    __declspec(dllexport) DWORD WINAPI XInputGetDSoundAudioDeviceGuids(DWORD i, GUID *render, GUID *capture)
    {
        loadReal();
        return g_guids ? g_guids(i, render, capture) : ERROR_DEVICE_NOT_CONNECTED;
    }
}
