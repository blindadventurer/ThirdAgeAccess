// The game as the mod sees it: string lookups (every text the game shows), the hero, the controller.
#include "game.h"
#include "nav.h"

#include <cmath>
#include <cstring>
#include <deque>
#include <mutex>
#include <set>
#include <vector>

namespace acc
{
    namespace
    {
        struct Lookup
        {
            uint32_t frame;
            std::string key, text;
            uint32_t caller;
        };
        std::deque<Lookup> lookups;
        std::set<std::string> seenKeys;

        struct Hold
        {
            uint16_t buttons = 0;
            int lx = -1, ly = -1;
            uint32_t until = 0;
        };
        std::mutex holdMutex;
        Hold hold;

        uint32_t lastState = 0xffffffffu;
    }

    void gameStart()
    {
        lookups.clear();
        seenKeys.clear();
        lastState = 0xffffffffu;
    }

    bool godMode = false;
    bool killMode = false;
    bool calmMode = false;

    // Random battles (port notes RECOMP_NOTES "random battles"; read live in PCSX2 2026-11-29 15:55): the encounter
    // manager 0x3a4f98 runs the active danger zone of its list at +0x118 (list +0x18 = the zone, type 0x177a at +0x10);
    // the zone's countdown (float +0x50) falls with time between +0x58 and +0x5c (20, 30 s) and a random battle starts
    // at 0.
    // More than one zone can run (a warg fight came in Moria with the list's first held, 16:10): every two seconds all
    // zone objects are found by their shape (type 0x177a at +0x10, limits +0x58 / +0x5c between 1 and 600 s) and
    // each one's countdown is held.
    static void calmTick()
    {
        static std::vector<uint32_t> zones;
        static uint32_t scannedAt = 0;
        const uint32_t now = gameFrame();
        if (zones.empty() || now - scannedAt > 120)
        {
            scannedAt = now;
            zones.clear();
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000; a + 0x60 < 0x2000000; a += 4)
            {
                uint32_t t;
                std::memcpy(&t, base + a + 0x10, 4);
                if (t != 0x177a)
                    continue;
                const float lo = rf(a + 0x58), hi = rf(a + 0x5c);
                if (lo >= 1.0f && lo <= 600.0f && hi >= lo && hi <= 600.0f && zones.size() < 64)
                    zones.push_back(a);
            }
        }
        for (const uint32_t zone : zones)
            if (r32(zone + 0x10) == 0x177a && rf(zone + 0x50) < 900.0f)
            {
                const float high = 999.0f;
                guestWrite(zone + 0x50, &high, 4);
            }
    }

    // Battle participants (US 0x3a5580, PAL 0x3a4980 + 0xC00): entries of 0x18 bytes, the actor at +8; enemies have
    // type 0x0D at actor +0x88, health at +0x9C (read in the port's fight 2026-11-29 15:45: three enemies at 1/0 hp under
    // TTA_CHEATS=kill, party type 0x00630008).
    static void killTick()
    {
        for (uint32_t i = 0; i < 16; ++i)
        {
            const uint32_t a = r32(0x3a5580 + i * 0x18 + 8);
            if (!validPtr(a))
                continue;
            if (r32(a + 0x88) != 0x0d)
                continue;
            const uint32_t hp = r32(a + 0x9c);
            if (hp > 1 && hp < 1000000)
            {
                const uint32_t one = 1;
                guestWrite(a + 0x9c, &one, 4);
            }
        }
    }

    // Party actors (0x3a6e50 + 0xba4 + k*0x20): health +0x9C, max health +0xD98, max AP +0xD9C, AP u16 at +0xA5E
    // (NOTEBOOK "Battle participants"; read live in PCSX2 2026-11-29: 177/177, AP 65/65).
    static void godTick()
    {
        const uint32_t count = r32(addr::kParty + 8);
        for (uint32_t k = 0; k < count && k < 8; ++k)
        {
            const uint32_t a = r32(addr::kParty + 0xba4 + k * 0x20);
            if (!validPtr(a))
                continue;
            const uint32_t hp = r32(a + 0x9c), maxHp = r32(a + 0xd98), maxAp = r32(a + 0xd9c);
            if (maxHp > 0 && maxHp < 100000 && hp < maxHp)
                guestWrite(a + 0x9c, &maxHp, 4);
            // AP kept full too: the 08:32 freeze was Cross on a greyed skill, not this write (proven 14:00-14:35)
            const uint16_t ap = r16(a + 0xa5e);
            if (maxAp > 0 && maxAp < 65536 && ap < maxAp)
            {
                const uint16_t v = static_cast<uint16_t>(maxAp);
                guestWrite(a + 0xa5e, &v, 2);
            }
        }
    }

    void gameFrameTick()
    {
        if (godMode)
            godTick();
        if (killMode)
            killTick();
        if (calmMode)
            calmTick();
        const uint32_t state = r32(addr::kGameState);
        if (state != lastState)
        {
            log("STATE %u -> %u at frame %u", lastState, state, gameFrame());
            lastState = state;
        }
    }

    void onString(uint32_t key, uint32_t text, uint32_t caller)
    {
        Lookup l{gameFrame(), str(key, 64), str(text, 600), caller};
        if (seenKeys.insert(l.key).second)
            log("STR %s -> \"%s\" (from %x)", l.key.c_str(), l.text.c_str(), caller);
        lookups.push_back(std::move(l));
        if (lookups.size() > 300)
            lookups.pop_front();
    }

    std::vector<std::string> recentStrings(size_t n)
    {
        std::vector<std::string> out;
        const size_t from = lookups.size() > n ? lookups.size() - n : 0;
        for (size_t i = from; i < lookups.size(); ++i)
        {
            char head[64];
            std::snprintf(head, sizeof(head), "%u %x ", lookups[i].frame, lookups[i].caller);
            out.push_back(head + lookups[i].key + " = " + lookups[i].text);
        }
        return out;
    }

    // The hero the player controls: the party member the camera looks at. Slot 0 is not always him: in the Rohan
    // village (test copy 2026-11-29, 5 members) slot 0 stood parked at (-169, 403, 2) while slot 4 walked under the
    // camera's look-at point (camera table 0x3dff00: object at +4, valid flag at +8, look-at at object +0x10, the
    // hero's head 1.3 m over his feet). Without a usable camera the last chosen slot stays.
    uint32_t heroActor()
    {
        const uint32_t count = r32(addr::kParty + 8);
        if (count == 0)
            return 0;
        static uint32_t slot = 0;
        const uint32_t cam = r32(0x3dff04);
        // only while the player walks (walking flag 0x3b26e4): in films the camera looks at the film's actors (the
        // Rohan bridge film looked at the parked members at y 403, test copy 06:47)
        if (r32(0x3b26e4) == 1 && r8(0x3dff08) != 0 && validPtr(cam))
        {
            const float lx = rf(cam + 0x10), ly = rf(cam + 0x14), lz = rf(cam + 0x18);
            float best = 25.0f; // within 5 m
            for (uint32_t k = 0; k < count && k < 8; ++k)
            {
                const uint32_t a = r32(addr::kParty + 0xba4 + k * 0x20);
                if (!validPtr(a))
                    continue;
                const float dx = rf(a + 0x40) - lx, dy = rf(a + 0x44) + 1.3f - ly, dz = rf(a + 0x48) - lz;
                const float d = dx * dx + dy * dy + dz * dz;
                if (d < best)
                    best = d, slot = k;
            }
        }
        if (slot >= count)
            slot = 0;
        // No member under the camera (after a hot reload the camera looked at (0, -100, 6), test copy 08:28, and the
        // slot stayed 0, parked at y 403): the parked members stand in clusters or far up/down (y 403, y -250);
        // when exactly one member stands alone at a level height, he is the hero.
        {
            const uint32_t cur = r32(addr::kParty + 0xba4 + slot * 0x20);
            const bool curParked = !validPtr(cur) || rf(cur + 0x44) > 300.0f || rf(cur + 0x44) < -200.0f;
            if (curParked)
            {
                int alone = -1, n = 0;
                for (uint32_t k = 0; k < count && k < 8; ++k)
                {
                    const uint32_t a = r32(addr::kParty + 0xba4 + k * 0x20);
                    if (!validPtr(a) || rf(a + 0x44) > 300.0f || rf(a + 0x44) < -200.0f)
                        continue;
                    bool near = false;
                    for (uint32_t j = 0; j < count && j < 8 && !near; ++j)
                    {
                        const uint32_t b = r32(addr::kParty + 0xba4 + j * 0x20);
                        near = j != k && validPtr(b) &&
                               std::hypot(rf(a + 0x40) - rf(b + 0x40), rf(a + 0x48) - rf(b + 0x48)) < 3.0f &&
                               std::fabs(rf(a + 0x44) - rf(b + 0x44)) < 3.0f;
                    }
                    if (!near)
                        alone = static_cast<int>(k), ++n;
                }
                if (n == 1)
                    slot = static_cast<uint32_t>(alone);
            }
        }
        const uint32_t a = r32(addr::kParty + 0xba4 + slot * 0x20);
        return validPtr(a) ? a : 0;
    }

    Vec3 heroPos()
    {
        const uint32_t a = heroActor();
        if (!a)
            return {};
        return {rf(a + 0x40), rf(a + 0x44), rf(a + 0x48)};
    }

    void holdPad(uint16_t buttons, int lx, int ly, uint32_t frames)
    {
        std::lock_guard lock(holdMutex);
        hold.buttons = buttons;
        hold.lx = lx;
        hold.ly = ly;
        hold.until = gameFrame() + frames;
    }

    uint64_t padReads = 0;
    AccessPad lastPad{};

    void onPad(int player, AccessPad *pad)
    {
        if (player != 0)
            return;
        ++padReads;
        lastPad = *pad;
        navPad(lastPad, pad); // a walk steers the stick; the player's own input stops it
        std::lock_guard lock(holdMutex);
        if (hold.until == 0)
            return;
        if (gameFrame() >= hold.until)
        {
            hold = {};
            return;
        }
        pad->buttons |= hold.buttons;
        if (hold.lx >= 0)
            pad->lx = static_cast<uint8_t>(hold.lx);
        if (hold.ly >= 0)
            pad->ly = static_cast<uint8_t>(hold.ly);
    }
}
