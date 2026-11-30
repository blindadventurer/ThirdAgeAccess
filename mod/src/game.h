// What the mod knows of the game (US build SLUS-21027 on the port): addresses, the string log, the controller.
#pragma once

#include "common.h"

#include <string>
#include <vector>

namespace acc
{
    namespace addr
    {
        constexpr uint32_t kFrame = 0x3b5720;      // game frame counter
        constexpr uint32_t kGameState = 0x3a5294;  // 6 exploring, 5 film or prompt, 3 battle (port notes)
        constexpr uint32_t kParty = 0x3a6e50;      // count +8, member k's actor at +0xba4 + k*0x20
        constexpr uint32_t kMapRecords = 0x3dff84; // -> "manC" table: count +0xc, records of 0x20 from +0x10
        constexpr uint32_t kEntityPool = 0x3bad18; // -> first slot (0x290 bytes, next at +0)
        constexpr uint32_t kTeleport = 0x11a880;   // TeleportActor(actor, position*, flag)
    }

    struct Vec3
    {
        float x = 0, y = 0, z = 0;
    };

    void gameStart();
    void gameFrameTick();
    void onString(uint32_t key, uint32_t text, uint32_t caller);
    void onPad(int player, AccessPad *pad);

    // For the dev server (game thread).
    uint32_t heroActor();
    Vec3 heroPos();
    std::vector<std::string> recentStrings(size_t n);
    // Hold buttons and the left stick for a number of game frames (the dev server's pad / stick commands).
    extern uint64_t padReads;
    extern AccessPad lastPad;
    void holdPad(uint16_t buttons, int lx, int ly, uint32_t frames);
    // Test only (dev server "god 1"): keep the party's health and action points full, so a bot never loses a
    // battle in PCSX2 (the port's test copy has TTA_CHEATS=win instead).
    extern bool godMode;
    // Test only (dev "kill 1"): enemies in a fight are held at 1 health, so any blow that lands fells them (as the
    // port's own TTA_CHEATS=kill); the fight ends as usual with its rewards.
    extern bool killMode;
    // Test only (dev "calm 1"): the active danger zone's countdown is held high, so no random battle starts; story
    // battles come from their own triggers.
    extern bool calmMode;
}
