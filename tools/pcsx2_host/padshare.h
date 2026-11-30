// padshare.h: the pad the mod drives, shared between pcsx2_host.exe (writer) and our xinput1_3.dll inside PCSX2
// (reader). Named "Local\ThirdAgeAccessPad_<PCSX2 pid>", so the player's and the dev copy never mix.
//
// Why: PCSX2 2.8.2 loads xinput1_3.dll ONLY from its own folder first ("commonly used by wrappers",
// pcsx2/Input/XInputSource.cpp Initialize), then the system's xinput1_4. Our xinput1_3.dll forwards to the system
// one and, while the host is alive, lays the mod's stick and buttons over XInput pad 0. The pad exists only inside
// that PCSX2: Windows, Steam and other programs never see it (the ViGEm pad did, 2026-11-29 15:20).
#pragma once
#include <cstdint>

#define THIRDAGE_PAD_MAGIC 0x50584154u // "TAXP"
#define THIRDAGE_PAD_VERSION 1u

struct ThirdAgePadShare
{
    uint32_t magic, version;
    volatile uint32_t seq;      // odd while the host writes
    volatile uint32_t hostTick; // GetTickCount() of the host's last write; older than 500 ms = host gone, pad ignored
    uint16_t buttons;           // XINPUT_GAMEPAD_* bits the mod holds
    uint8_t leftTrigger, rightTrigger;
    int16_t lx, ly, rx, ry;     // XInput convention: +y = up
    uint32_t drive;             // 1 = the mod holds the stick (its stick replaces the real one), 0 = real stick
    volatile uint32_t reads;    // XInputGetState calls on pad 0 seen by the wrapper (proof that PCSX2 reads it)
    volatile uint32_t realPad;  // 1 when a real pad answers on slot 0
};
