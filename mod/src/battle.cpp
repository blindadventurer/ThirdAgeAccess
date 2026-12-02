// Battles spoken (the player 2026-11-30: the chosen enemy, the chosen party member for a heal or buff, and the
// damage dealt and taken with who took it were all silent). Ported from the PAL companion (companion\battle.py,
// proven 2026-10-30) with the US addresses (PAL + 0xC00), re-proven in PCSX2 2026-11-30 17:34-17:40:
// - participants 0x3a5580: entries of 0x18 bytes, actor at +8; type +0x88 (0x0D enemy, 0x00630008 party),
//   health +0x9C, max health +0xD98, AP u16 +0xA5E, max AP +0xD9C, runtime number +0x80, NPC record +0xAA0 (keys:
//   name +0x10 "_nm", short name +0x20 "_sn");
// - the target the cursor is on: 0x3a5b40 = how many characters the action is aimed at, their actors from 0x3a5b44
//   (RAM diff over three cursor places on three orcs, then Idrial's heal: Berethor, then Idrial, each matching the
//   highlighted one on the screenshot). 0x3a5ae4 (the PAL companion's TARGET_COUNT + 0xC00) is NOT the cursor: it
//   lists the candidates and lagged the cursor (screenshot t3);
// - damage: the health words change (orc 102 -> 67 with "35 HP" on screen); "Missed!" in DRAW_TEXT 0x4179D0;
// - the one acting: 0x3a5bc0 (RAM diff: Berethor while the player chose his target, the orc while it aimed at
//   Berethor; live 18:15: Berethor, then the orc at its attack);
// - in a battle the game state is 6 (not 3) and the walking flag 0x3B26E4 is 0;
// - the Start menu's shown character (Use Item, Stats, Equip: L1 / R1 "Character"): 0x359514 holds his actor (RAM
//   diff 2026-11-30 20:5x: Berethor, R1 Idrial, L1 Berethor; the only such word). Use Item applies the item to him.
#include "battle.h"
#include "common.h"
#include "game.h"
#include "nav.h"
#include "speech.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <vector>

namespace acc
{
    namespace
    {
        constexpr uint32_t kParticipants = 0x3a5580, kAimed = 0x3a5b40, kActing = 0x3a5bc0, kDrawText = 0x4179D0;
        constexpr uint32_t kTypeEnemy = 0x0d, kTypeParty = 0x00630008;

        bool inBattle = false;
        bool primed = false;                // the first frame of a fight read: later newcomers are reinforcements
        std::vector<uint32_t> extras;       // enemies outside the table, met under the cursor (the siege's ladders)
        std::map<uint32_t, bool> seenAlive; // enemies alive in this fight (the table keeps the last fight's dead)
        std::vector<std::string> arrivals;  // "Новый враг: ..." not spoken yet
        std::vector<uint32_t> lastAim;
        std::map<uint32_t, int32_t> lastHp; // actor -> health last frame
        struct Change
        {
            uint32_t actor;
            int32_t before, after;
        };
        std::vector<Change> pending; // health changes not spoken yet (gathered for a moment: one hit, several targets)
        uint32_t pendingFrame = 0;

        // Guests who fight on the player's side carry the enemy type 0x0D (Helm's Deep 2026-12-02: Legolas and Gimli,
        // name keys npc_legolas_nm, "Gimli, Son of Gloin"; no side field found in the table entry), so they were
        // listed as enemies and their turns said "Ход врага". They are told by name.
        bool isGuest(uint32_t a)
        {
            if (r32(a + 0x88) != kTypeEnemy)
                return false;
            const uint32_t rec = r32(a + 0xaa0);
            if (!validPtr(rec))
                return false;
            std::string k = str(rec + 0x10, 16);
            for (auto &c : k)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            static const char *const kGuests[] = {"legolas", "gimli", "aragorn", "gandalf",   "faramir",
                                                  "eowyn",   "eomer", "theoden", "treebeard", "haldir"};
            for (const char *g : kGuests)
                if (k.find(g) != std::string::npos)
                    return true;
            return false;
        }
        bool isEnemy(uint32_t a) { return r32(a + 0x88) == kTypeEnemy && !isGuest(a); }

        std::vector<uint32_t> participants()
        {
            std::vector<uint32_t> party, enemies;
            for (uint32_t i = 0; i < 16; ++i)
            {
                const uint32_t a = r32(kParticipants + i * 0x18 + 8);
                if (!validPtr(a))
                    break;
                const uint32_t t = r32(a + 0x88);
                if (t == kTypeParty || isGuest(a))
                    party.push_back(a);
                else if (t == kTypeEnemy)
                    enemies.push_back(a);
            }
            for (const uint32_t a : extras)
                if (validPtr(a) && isEnemy(a) && std::find(enemies.begin(), enemies.end(), a) == enemies.end())
                    enemies.push_back(a);
            // enemies by their runtime number: the table itself is reordered by the turn queue
            // ties broken by address: with equal numbers the order changed between calls and two of three "Elite Orc
            // Sword Warrior" were both called 2 (Rohan 21:15)
            std::sort(enemies.begin(), enemies.end(), [](uint32_t x, uint32_t y)
                      { return r32(x + 0x80) != r32(y + 0x80) ? r32(x + 0x80) < r32(y + 0x80) : x < y; });
            enemies.erase(std::unique(enemies.begin(), enemies.end()), enemies.end());
            party.insert(party.end(), enemies.begin(), enemies.end());
            return party;
        }

        std::string baseName(uint32_t actor)
        {
            const uint32_t rec = r32(actor + 0xaa0);
            if (!validPtr(rec))
                return "";
            const std::string nm = str(rec + 0x10, 16), sn = str(rec + 0x20, 16);
            const bool enemy = isEnemy(actor);
            std::string t = gameTextOf(enemy || sn.empty() ? nm : sn);
            if (t.empty())
                t = gameTextOf(nm);
            return t.empty() ? nm : t;
        }

        // "Orc Sword Warrior 2" when several enemies share a name
        std::string label(uint32_t actor)
        {
            std::string name = baseName(actor);
            if (name.empty())
                name = "без имени";
            if (!isEnemy(actor))
                return name;
            int same = 0, mine = 0;
            for (const uint32_t a : participants())
                if (isEnemy(a) && baseName(a) == name)
                {
                    ++same;
                    if (a == actor)
                        mine = same;
                }
            return same > 1 ? name + " " + std::to_string(mine) : name;
        }

        int32_t hp(uint32_t a) { return static_cast<int32_t>(r32(a + 0x9c)); }
        int32_t maxHp(uint32_t a) { return static_cast<int32_t>(r32(a + 0xd98)); }

        std::string fallen(uint32_t a)
        {
            if (!isEnemy(a))
                return ", без сознания";
            return baseName(a).find("Ladder") != std::string::npos ? ", разрушена" : ", повержен";
        }

        std::string describe(uint32_t a)
        {
            if (hp(a) <= 0)
                return label(a) + fallen(a);
            std::string s = label(a) + ", здоровье " + std::to_string(hp(a));
            if (maxHp(a) > 0)
                s += " из " + std::to_string(maxHp(a));
            return s;
        }

        // A living enemy in the table and the hero not walking (the table keeps the last fight, its enemies at 0)
        bool battleNow()
        {
            if (r32(0x3B26E4) == 1)
                return false;
            for (const uint32_t a : participants())
                if (isEnemy(a) && hp(a) > 0 && hp(a) < 1000000)
                    return true;
            return false;
        }

        std::string lastText;
        std::string drawText()
        {
            std::wstring w;
            for (uint32_t i = 0; i < 64; ++i)
            {
                const uint16_t c = r16(kDrawText + i * 2);
                if (!c)
                    break;
                w += static_cast<wchar_t>(c);
            }
            return utf8(w);
        }

        void flushChanges(bool force)
        {
            if (!arrivals.empty())
            {
                std::string line;
                for (const std::string &a : arrivals)
                    line += (line.empty() ? "" : ". ") + a;
                arrivals.clear();
                log("BATTLE new: %s", line.c_str());
                speak(line, false);
            }
            if (pending.empty() || (!force && gameFrame() - pendingFrame < 12))
                return;
            std::string line;
            for (const Change &c : pending)
            {
                const int32_t d = c.after - c.before;
                std::string s;
                if (d < 0)
                {
                    s = label(c.actor) + ": урон " + std::to_string(-d);
                    if (c.after <= 0)
                        s += fallen(c.actor);
                    else
                        s += ", осталось " + std::to_string(c.after) + " из " + std::to_string(maxHp(c.actor));
                }
                else
                    s = label(c.actor) + ": плюс " + std::to_string(d) + " здоровья, теперь " + std::to_string(c.after) +
                        " из " + std::to_string(maxHp(c.actor));
                line += (line.empty() ? "" : ". ") + s;
            }
            pending.clear();
            log("BATTLE hp: %s", line.c_str());
            speak(line, false);
        }

        // health changes: who, how much, how much is left (heals too, not while the dev god mode refills the party)
        void healthChanges()
        {
            for (const uint32_t a : participants())
            {
                const int32_t h = hp(a);
                const auto it = lastHp.find(a);
                // Reinforcements (the siege's Ladder fighters, the Sappers through the wall): a new actor in the table,
                // or a fallen one's place taken again at full health (said "плюс 6904 здоровья" until 2026-12-03)
                const bool arrived = primed && isEnemy(a) && h > 0 && h < 1000000 &&
                                     (it == lastHp.end() || (it->second <= 0 && h == maxHp(a)));
                if (isEnemy(a) && h > 0)
                    seenAlive[a] = true;
                if (arrived)
                {
                    arrivals.push_back("Новый враг: " + describe(a));
                    lastHp[a] = h;
                    continue;
                }
                // an overkill dips below 0 for a moment (1 -> -50 -> 0 on a 51 hit, 17:51:52): the dip is the hit, the
                // climb back to 0 is not a heal
                const bool backToZero = it != lastHp.end() && it->second < 0 && h == 0;
                if (it != lastHp.end() && it->second != h && !backToZero && h > -1000000 && h < 1000000)
                {
                    const bool heal = h > it->second;
                    if (!(heal && godMode && r32(a + 0x88) == kTypeParty) && !(killMode && h == 1 && isEnemy(a)))
                    {
                        bool merged = false;
                        for (Change &c : pending)
                            if (c.actor == a)
                                c.after = h, merged = true;
                        if (!merged)
                            pending.push_back({a, it->second, h});
                        pendingFrame = gameFrame();
                    }
                }
                lastHp[a] = h;
            }
        }
    }

    namespace
    {
        uint32_t menuShown = 0;
        // L1 / R1 in the Start menu: who is shown now (the item goes to him); silent in the game until now
        void menuCharacterFrame()
        {
            const bool menuOpen = r32(0x3b29a0 + 0x24) != 0 && r32(0x3B26E4) != 1;
            const uint32_t a = menuOpen ? r32(0x359514) : 0;
            if (!menuOpen || !validPtr(a) || r32(a + 0x88) != kTypeParty)
            {
                if (!menuOpen)
                    menuShown = 0;
                return;
            }
            if (menuShown && a != menuShown)
            {
                std::string line = label(a) + ", здоровье " + std::to_string(hp(a)) + " из " + std::to_string(maxHp(a));
                log("MENU character %08x: %s", a, line.c_str());
                speak(line, true);
            }
            menuShown = a;
        }
    }

    void battleReset()
    {
        menuShown = 0;
        inBattle = false;
        primed = false;
        extras.clear();
        seenAlive.clear();
        arrivals.clear();
        lastAim.clear();
        lastHp.clear();
        pending.clear();
    }

    void battleFrame()
    {
        const bool now = battleNow();
        if (inBattle && !now)
        {
            // the blow that fells the last enemy: its health change is this frame's, read it before leaving
            healthChanges();
            flushChanges(true);
        }
        if (now != inBattle)
        {
            inBattle = now;
            lastAim.clear();
            lastHp.clear();
            pending.clear();
            primed = false;
            extras.clear();
            seenAlive.clear();
            arrivals.clear();
            if (now)
            {
                // only the living: the table keeps the last fight's dead ("npc_wilgrntH_sn, повержен" opened every
                // later fight in Eregion, player's test 2026-12-01)
                std::string line, guests;
                for (const uint32_t a : participants())
                    if (isEnemy(a) && hp(a) > 0 && hp(a) < 1000000)
                        line += (line.empty() ? "" : ". ") + describe(a);
                    else if (isGuest(a) && hp(a) > 0)
                        guests += (guests.empty() ? "" : ", ") + label(a);
                if (!guests.empty())
                    line += ". С вами сражается " + guests;
                log("BATTLE start: %s", line.c_str());
                speak("Бой. " + line, false);
            }
        }
        if (!inBattle)
        {
            menuCharacterFrame();
            return;
        }

        // the target under the cursor (several for an action aimed at a group)
        std::vector<uint32_t> aim;
        const uint32_t n = r32(kAimed);
        if (n > 0 && n <= 8)
            for (uint32_t i = 0; i < n; ++i)
                if (const uint32_t a = r32(kAimed + 4 + i * 4); validPtr(a))
                {
                    aim.push_back(a);
                    // a ladder is aimed at but is not in the table: its damage is followed from now on
                    if (isEnemy(a) && std::find(extras.begin(), extras.end(), a) == extras.end())
                    {
                        bool inTable = false;
                        for (uint32_t k = 0; k < 16 && !inTable; ++k)
                            inTable = r32(kParticipants + k * 0x18 + 8) == a;
                        if (!inTable)
                        {
                            extras.push_back(a);
                            lastHp[a] = hp(a);
                            seenAlive[a] = true;
                            log("BATTLE extra %08x: %s", a, describe(a).c_str());
                        }
                    }
                }
        if (aim != lastAim)
        {
            if (!aim.empty())
            {
                std::string line;
                for (const uint32_t a : aim)
                    line += (line.empty() ? "" : ". ") + describe(a);
                const uint32_t acting = r32(kActing);
                const bool enemyTurn = validPtr(acting) && isEnemy(acting);
                log("BATTLE aim %u by %08x%s: %s", n, acting, enemyTurn ? " (enemy)" : "", line.c_str());
                if (enemyTurn)
                {
                    std::string targets;
                    for (const uint32_t a : aim)
                        targets += (targets.empty() ? "" : ", ") + label(a);
                    flushChanges(true);
                    speak("Ход врага: " + label(acting) + ", цель " + targets, false);
                }
                else
                    speak("Цель: " + line, true);
            }
            lastAim = aim;
        }

        // a miss shows only as text
        const std::string text = drawText();
        if (text != lastText)
        {
            lastText = text;
            if (text == "Missed!")
            {
                flushChanges(true);
                log("BATTLE missed");
                speak("Промах", false);
            }
        }

        healthChanges();
        primed = true;
        flushChanges(false);
    }

    bool battleActive() { return inBattle; }

    std::string battleSummary()
    {
        if (!inBattle)
            return "";
        std::string line;
        for (const uint32_t a : participants())
            if (!isEnemy(a) || hp(a) > 0 || seenAlive.count(a))
                line += (line.empty() ? "" : ". ") + describe(a);
        return line;
    }
}
