// Navigation on the port (US build). Ported from the PCSX2 route's scanner.py, autowalk.py and teleport.py.
//
// Facts used (NOTEBOOK.md): entity pool head 0x3BAD18 (slots of 0x290 bytes: next at +0, position at +0x40, name id
// +0x84, type +0x88, container state +0x174, 0 = opened); the map's record table *(0x3dff84) ("manC": count +0xC,
// records of 0x20 from +0x10: id, name[28]); the hero = party member 0's actor (0x3a6e50 + 0xba4), position at +0x40;
// camera forward x, y, z at 0x3B5F70 (PAL 0x3B5370 + 0xC00, read live 2026-11-28); trigger handles with signature
// 0x00020AF0 at +0x24 (name id +4, placement blob +0x1C, position blob+0x70); the game's TeleportActor 0x11a880(actor,
// position*, 1), which copies the position to actor+0x40 and +0x50 and rebuilds the actor's matrix.
// Directions: heading = atan2(x, z) in degrees; screen right is forward turned by -90 degrees.
#include "nav.h"
#include "battle.h"
#include "game.h"
#include "navmap.h"
#include "collnav.h"
#include "speech.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <ctime>
#include <cstring>
#include <map>
#include <unordered_map>
#include <vector>

namespace acc
{
    namespace
    {
        // The game's camera table 0x3dff00 (entries of 0x1c: render context, camera object, active byte at +8; the
        // camera update 0x1aabb8 builds the view from the object: eye at +0, look-at point at +0x10, a direction at
        // +0x20; Ghidra 2026-11-28). Proven live: the look-at point is the hero's head, the eye just behind it, and the
        // stick's up walks along eye -> look-at (test copy: rel 0 over four samples, left +75, right -75 as the camera
        // swings after the hero). 0x3B5F70 (PAL + 0xC00) held garbage in the test copy: not used.
        constexpr uint32_t kCameraTable = 0x3dff00;
        constexpr uint32_t kWalkingFlag = 0x3B26E4;  // PAL 0x3B1AE4 + 0xC00: 1 while walking freely (0 in a menu, live)
        constexpr uint32_t kMessageKind = 0x3B3788;  // menus.cpp
        constexpr uint32_t kHandleSig = 0x00020AF0;
        constexpr float kSameFloor = 3.0f;
        constexpr float kPi = 3.14159265f;

        float wrap(float a)
        {
            while (a > 180.0f)
                a -= 360.0f;
            while (a <= -180.0f)
                a += 360.0f;
            return a;
        }
        float heading(float dx, float dz) { return std::atan2(dx, dz) * 180.0f / kPi; }

        std::string metres(float d)
        {
            const int n = static_cast<int>(std::lround(d));
            const char *w = "метров";
            if (n % 10 == 1 && n % 100 != 11)
                w = "метр";
            else if (n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14))
                w = "метра";
            return std::to_string(n) + " " + w;
        }

        // ---- names ----

        uint32_t namesTable = 0, namesCount = 0;
        std::unordered_map<uint32_t, std::string> names;

        void loadNames()
        {
            const uint32_t t = r32(addr::kMapRecords);
            if (!validPtr(t) || std::memcmp(ram() + (t & 0x1ffffffu), "manC", 4) != 0)
            {
                names.clear();
                namesTable = 0;
                return;
            }
            const uint32_t count = r32(t + 0xC);
            if (t == namesTable && count == namesCount)
                return;
            names.clear();
            for (uint32_t k = 0; k < count && k < 20000; ++k)
            {
                const uint32_t e = t + 0x10 + k * 0x20;
                names[r32(e)] = str(e + 4, 28);
            }
            namesTable = t;
            namesCount = count;
            log("SCAN names: table %08x, %u names", t, count);
            std::vector<uint32_t> ids;
            for (const auto &n : names)
                ids.push_back(n.first);
            std::sort(ids.begin(), ids.end());
            std::string key = std::to_string(count);
            for (size_t i = 0; i < 2 && i < ids.size(); ++i)
                key += "_" + names[ids[i]];
            navmapLevel(key);
        }

        // A localised text by its key, read from the game's string table: there each key is followed by its text
        // ("qst_1101_nm\0Journey to the Elf Outpost\0" at 0xbd22a6, ram_15000.bin; the game's lookup 0x190a68
        // returns that address). Other copies of a key sit in key lists, followed by another key: skipped. Never
        // through call_game: a lookup called inside the hook froze the game once (2026-11-28).
        std::map<std::string, std::string> textCache;
        bool looksLikeKey(const std::string &s)
        {
            // keys have capitals too ("npc_wilgrntH_sn" followed "npc_wilgrntH_nm" in the NPC record itself and was
            // spoken for the Wild Man Sword Rabble, player's test 2026-12-01): a key is one word with an underscore
            if (s.empty())
                return true;
            for (unsigned char c : s)
                if (!(std::isalnum(c) || c == '_'))
                    return false;
            return s.find('_') != std::string::npos;
        }
        std::string gameText(const std::string &key)
        {
            const auto c = textCache.find(key);
            if (c != textCache.end())
                return c->second;
            std::string out;
            const uint8_t *base = ram(), *end = base + 0x2000000;
            const std::string needle = key + '\0';
            for (const uint8_t *at = base + 0x100001; out.empty();)
            {
                at = static_cast<const uint8_t *>(std::search(at, end, needle.begin(), needle.end()));
                if (at == end)
                    break;
                if (at[-1] == 0)
                {
                    const std::string text = str(static_cast<uint32_t>(at - base) + static_cast<uint32_t>(needle.size()), 200);
                    if (!looksLikeKey(text))
                        out = text;
                }
                ++at;
            }
            textCache[key] = out;
            log("SCAN text %s -> %s", key.c_str(), out.c_str());
            return out;
        }

        // Chapter 1's map markers -> quest names (PAL facts: QstMsg order = quests 1101-1109).
        const std::map<std::string, std::string> kMarkerQuests = {
            {"EquipOtpst", "qst_1101_nm"}, {"DefCarav", "qst_1102_nm"}, {"ResCah", "qst_1103_nm"},
            {"ElfAlt", "qst_1104_nm"},     {"RecMap", "qst_1106_nm"},   {"FindHad", "qst_1107_nm"},
            {"WesMoria", "qst_1108_nm"}};

        // ---- quest states (the journal's own source) ----
        // QuestDTB: *(0x3d48c8) -> records of 0x50 bytes, count at 0x3d48c4: +0 code as four letters ("1401"), +4 short
        // index into the state bytes at 0x3a6ce6 (0 not started, 1 started, 2 completed), +8 name key "qst_1401_nm",
        // +0x18 description key, +0x28 goal key, +0x4f chapter number (11 Eregion, 12 West Moria, 14 East Moria).
        // The Quests tab's filler 0x1f9138 reads them through 0x168960 / 0x197580 (Ghidra, proven live 2026-11-29).
        struct QuestInfo
        {
            std::string code, nameKey;
            int state = 0, chapter = 0, index = 0;
        };
        std::vector<QuestInfo> questTable()
        {
            std::vector<QuestInfo> out;
            const uint32_t count = r32(0x3d48c4), tab = r32(0x3d48c8);
            if (!validPtr(tab) || count > 400)
                return out;
            for (uint32_t k = 0; k < count; ++k)
            {
                const uint32_t a = tab + k * 0x50;
                QuestInfo q;
                q.code = str(a, 4);
                q.nameKey = str(a + 8, 16);
                const int16_t idx = static_cast<int16_t>(r16(a + 4));
                q.state = (idx >= 0 && idx < 0x100) ? r8(0x3a6ce6 + idx) : 0;
                q.chapter = r8(a + 0x4f);
                q.index = idx;
                out.push_back(q);
            }
            // A quest of a later chapter cannot have started: 1401 "Reach The Bridge of Khazad-dum" (chapter 14) has
            // index 0, and the byte at 0x3a6ce6 + 0 read 1 in Eregion (PCSX2 2026-11-30 18:06), so Delete named it
            // there (a spoiler). The current chapter is the highest one with a started or finished quest of index > 0.
            int current = 0;
            for (const QuestInfo &q : out)
                if (q.state > 0 && q.index > 0)
                    current = std::max(current, q.chapter);
            for (QuestInfo &q : out)
                if (current && q.chapter > current)
                    q.state = 0;
            return out;
        }
        int questState(const std::string &nameKey)
        {
            for (const QuestInfo &q : questTable())
                if (q.nameKey == nameKey)
                    return q.state;
            return -1;
        }

        // ---- the scanner ----

        enum Cat
        {
            kAll,
            kChest,
            kSave,
            kQuest,
            kStory, // the level's one-shot story triggers not fired yet (riders, quest steps, fights)
            kLink,
            kLater, // not now: no way there yet, an inactive or finished quest place, an opened chest
            kCats
        };
        const char *kCatNames[kCats] = {"Всё", "Сундуки и тайники", "Точки сохранения", "Задания", "Сюжет", "Переходы",
                                        "Пока недоступно"};

        struct Entry
        {
            uint32_t slot = 0, id = 0, checkAt = 0, posAt = 0, stateAt = 0;
            std::string name, kind;
            Cat cat = kAll;
            bool opened = false;
            bool objective = false; // the game shows it on the minimap as a goal (the orange dot)
            Vec3 pos;
            std::string later; // why it is in "Пока недоступно" ("" = available now)
            std::string quest; // a story step whose name shares words with this started quest's name
        };
        // reachability per object id (collReach), refreshed every 5 s or 10 m of walking or when the meshes change
        std::unordered_map<uint32_t, int8_t> reachOf;
        uint32_t reachFrame = 0;
        Vec3 reachPos;
        uint64_t reachMesh = 0;
        std::vector<Entry> entries;
        int cat = kAll;
        uint32_t selected = 0;      // name id of the entry last spoken
        uint32_t builtFrame = 0;
        Vec3 builtPos;
        uint32_t poolHead = 0;

        bool classify(const std::string &n, uint32_t type, Entry &e)
        {
            if (type == 0x22)
            {
                if (n.find("Buffer") != std::string::npos || n.rfind("Spare_", 0) == 0)
                    return false; // parked spares (Moria: Spare_gamesave1 and Spare_moriachest1 on one spot)
                std::string low = n;
                for (char &c : low)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                // gamesave01 (Eregion), Entrance_gamesave (Moria), GameSave_Stable (Helm's Deep), Courtyard_SavePoint
                // (Minas Tirith: spoken as "Контейнер" until 2026-11-30)
                if (low.find("gamesave") != std::string::npos || low.find("savepoint") != std::string::npos)
                    e.kind = "Точка сохранения", e.cat = kSave;
                else if (n.rfind("DwarfRune", 0) == 0) // West Moria: "Find Seven Dwarf Runes" (chests by the statues)
                    e.kind = "Руна гномов", e.cat = kQuest;
                else if (n.rfind("Container_Invisible", 0) == 0)
                    e.kind = "Тайник", e.cat = kChest;
                else if (n.find("Chest") != std::string::npos)
                    e.kind = "Сундук", e.cat = kChest;
                else
                    e.kind = "Контейнер", e.cat = kChest;
                return true;
            }
            if (type == 0x00 && n.rfind("MapBlink_", 0) != 0 && n.find("Blink") != std::string::npos)
            {
                // other chapters name their quest places differently (Moria: MidQuest_Blink2, PitQuest_Blink1,
                // DwarfVaultBlinky); the game's own goal flag says which one is current
                e.kind = "Метка задания"; // no internal name: it can tell what comes (No spoilers, 2026-11-30)
                e.cat = kQuest;
                return true;
            }
            if (type == 0x06 && n.rfind("SecretDoor", 0) == 0)
            {
                e.kind = "Тайная дверь", e.cat = kLink;
                return true;
            }
            if (type == 0x00 && n.rfind("MapBlink_", 0) == 0)
            {
                const std::string shortName = n.substr(9);
                std::string label; // the internal name is never spoken (No spoilers): only the journal's quest name
                const auto q = kMarkerQuests.find(shortName);
                if (q != kMarkerQuests.end())
                {
                    if (const std::string t = gameText(q->second); !t.empty())
                        label = t;
                    if (questState(q->second) == 2)
                        label += ", выполнено";
                }
                e.kind = label.empty() ? std::string("Метка задания") : "Метка задания: " + label;
                e.cat = kQuest;
                return true;
            }
            return false;
        }

        Vec3 v3(uint32_t a) { return {rf(a), rf(a + 4), rf(a + 8)}; }
        float dist3(const Vec3 &a, const Vec3 &b)
        {
            return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
        }

        void handles(std::vector<Entry> &out)
        {
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000 + 0x24; a + 4 < 0x2000000; a += 4)
            {
                uint32_t v;
                std::memcpy(&v, base + a, 4);
                if (v != kHandleSig)
                    continue;
                const uint32_t q = a - 0x24, nid = r32(q + 4), blob = r32(q + 0x1C);
                const auto it = names.find(nid);
                if (it == names.end() || it->second.find("Teleport") == std::string::npos || !validPtr(blob))
                    continue;
                Entry e;
                e.slot = q, e.id = nid, e.checkAt = q + 4, e.posAt = blob + 0x70, e.name = it->second;
                e.kind = "Переход", e.cat = kLink, e.pos = v3(e.posAt);
                out.push_back(e);
            }
        }

        // The level's zone triggers (Trig_Zone*, not the camera ones): walking through one makes the level script
        // load the next zones' ground (NOTEBOOK: zones stream by walking).
        struct ZoneTrig
        {
            uint32_t id;
            std::string name;
            Vec3 pos;
        };
        std::vector<ZoneTrig> zoneTriggers()
        {
            loadNames();
            std::vector<ZoneTrig> out;
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000 + 0x24; a + 4 < 0x2000000; a += 4)
            {
                uint32_t v;
                std::memcpy(&v, base + a, 4);
                if (v != kHandleSig)
                    continue;
                const uint32_t q = a - 0x24, nid = r32(q + 4), blob = r32(q + 0x1C);
                const auto it = names.find(nid);
                // zone triggers and zone links: Eregion Trig_Zone*, doors Trig_*OutTeleport, Trig_Teleport_A_to_B;
                // West Moria names them by area (Mine_Trigger3, UpMorThrone_Trigger2, MidMorTun2_Trigger1,
                // BackupTrig_..); not films (IGC), effects (VFX), sound banks (Bank) or cameras
                if (it == names.end() || !validPtr(blob))
                    continue;
                const std::string &tn = it->second;
                // East Moria names them Mau1_ZoneTrig, PostMau_ZoneTrig (level script scripts[180..187, 203]: each sets
                // the zones kept loaded, 900 {..}; the Mausoleum's east hall loaded only through Mau4/Mau5, 21:20)
                const bool zoneLike = tn.rfind("Trig_Zone", 0) == 0 || tn.find("ZoneTrig") != std::string::npos ||
                                      tn.find("Teleport") != std::string::npos ||
                                      tn.find("_Trigger") != std::string::npos || tn.rfind("BackupTrig", 0) == 0;
                if (!zoneLike || tn.find("Cam") != std::string::npos || tn.rfind("IGC", 0) == 0 ||
                    tn.rfind("VFX", 0) == 0 || tn.find("Bank") != std::string::npos || tn.rfind("AT_", 0) == 0)
                    continue;
                const Vec3 p = v3(blob + 0x70);
                if (p.x == 0 && p.y == 0 && p.z == 0)
                    continue;
                out.push_back({nid, it->second, p});
            }
            return out;
        }

        // Every placed trigger's box (placement blob of the handle: +0x20 length along u and width along v, +0x40 u,
        // +0x50 v, +0x70 centre; Rohan's Trigger_Bridge_Morwain 16.73 x 2.5 matched the throw points, 2026-11-30)
        std::vector<TrigBox> triggerBoxes()
        {
            loadNames();
            std::vector<TrigBox> out;
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000 + 0x24; a + 4 < 0x2000000; a += 4)
            {
                uint32_t v;
                std::memcpy(&v, base + a, 4);
                if (v != kHandleSig)
                    continue;
                const uint32_t q = a - 0x24, blob = r32(q + 0x1C);
                if (!validPtr(blob))
                    continue;
                TrigBox b;
                const float len = rf(blob + 0x20), wid = rf(blob + 0x24);
                b.ux = rf(blob + 0x40), b.uz = rf(blob + 0x48), b.vx = rf(blob + 0x50), b.vz = rf(blob + 0x58);
                b.c = v3(blob + 0x70);
                if (!(len > 0.2f && len < 300.0f && wid > 0.2f && wid < 300.0f) ||
                    std::fabs(std::hypot(b.ux, b.uz) - 1.0f) > 0.05f || std::fabs(std::hypot(b.vx, b.vz) - 1.0f) > 0.05f ||
                    !std::isfinite(b.c.x) || (b.c.x == 0 && b.c.z == 0))
                    continue;
                b.hu = len * 0.5f, b.hv = wid * 0.5f;
                const auto it = names.find(r32(q + 4));
                b.name = it == names.end() ? "" : it->second;
                // sound areas never move the hero; a one-shot trigger that has fired (flags +0x20: bit 0 fired, bit 2
                // fires every time) will not fire again (Rohan 21:15: AT_E2C3_Plns18 and the riders' fired triggers
                // were kept out of because a learned link's entry lay in them)
                const uint32_t flags = r32(q + 0x20);
                if (b.name.rfind("AT_", 0) == 0 || ((flags & 1u) && !(flags & 4u)))
                    continue;
                out.push_back(b);
            }
            return out;
        }

        // The story steps a sighted player learns from films and the quest journal, not from the minimap: the
        // level's one-shot triggers (trigger object +0x20 flags: bit 0 fired, bit 2 fires every time; Ghidra
        // 0x1b6498) that have not fired, without cameras, films, sound, fog, debug and zone helpers (the player
        // 2026-11-30: Rohan's riders are triggers, not markers). Spoken as "Место по сюжету" or by the started quest it
        // belongs to (never the trigger's own name: No spoilers).
        void storyHandles(std::vector<Entry> &out)
        {
            static const char *skip[] = {"Cam", "IGC", "Igc", "VFX", "Vfx", "Bank", "Audio", "Aud_", "AT_", "fog", "Fog",
                                         "rand", "Rand", "Shortcut", "Spare", "UI_", "Test", "Backup", "backup", "heat",
                                         "HEAT", "Debug", "debug", "Temp", "Buffer", "Xtra", "mockup", "Death", "Kill",
                                         "Fall", "Map", "Zone", "Light", "Sound", "Prime", "preload", "Load", "Teleport",
                                         "Fade", "fade", "seqInst", "Capacitor", "Sfx", "SFX", "Music", "Amb"};
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000 + 0x24; a + 4 < 0x2000000; a += 4)
            {
                uint32_t v;
                std::memcpy(&v, base + a, 4);
                if (v != kHandleSig)
                    continue;
                const uint32_t q = a - 0x24, nid = r32(q + 4), blob = r32(q + 0x1C), flags = r32(q + 0x20);
                if ((flags & 1u) || (flags & 4u) || !validPtr(blob))
                    continue;
                const auto it = names.find(nid);
                if (it == names.end())
                    continue;
                const std::string &tn = it->second;
                bool bad = false;
                for (const char *w : skip)
                    bad = bad || tn.find(w) != std::string::npos;
                if (bad)
                    continue;
                const Vec3 p = v3(blob + 0x70);
                if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) || (p.x == 0 && p.y == 0 && p.z == 0) ||
                    std::fabs(p.x) > 5000 || std::fabs(p.y) > 2000 || std::fabs(p.z) > 5000)
                    continue; // unplaced logic triggers
                Entry e;
                e.slot = q, e.id = nid, e.checkAt = q + 4, e.posAt = blob + 0x70, e.name = tn;
                // the trigger's own name (riders, AltarBattle, balrog...) tells what will happen: logged, never spoken
                e.kind = "Место по сюжету", e.cat = kStory, e.pos = p;
                out.push_back(e);
            }
        }

        // The started quests (quest table *(0x3d48c8), 0x50-byte records, code as text at +0, index +4, count
        // 0x3d48c4; state byte 0x3a6ce6 + index, 1 = started; NOTEBOOK "Quest states PROVEN") with the words of
        // their names (4+ letters, lower case): a story trigger named with them is a step of that quest (Rohan's
        // "Riders in the village" -> Trigger_Riders_Village; the player 2026-11-30).
        std::vector<std::pair<std::string, std::vector<std::string>>> startedQuests()
        {
            std::vector<std::pair<std::string, std::vector<std::string>>> out;
            const uint32_t count = r32(0x3d48c4), table = r32(0x3d48c8);
            if (!validPtr(table))
                return out;
            const std::vector<QuestInfo> all = questTable();
            for (uint32_t i = 0; i < count && i < 200; ++i)
            {
                const uint32_t rec = table + i * 0x50;
                const uint32_t idx = r32(rec + 4) & 0xffff;
                if (r8(0x3a6ce6 + idx) != 1)
                    continue;
                std::string code = str(rec, 4);
                bool laterChapter = false; // questTable's chapter rule (no quest of a later chapter)
                for (const QuestInfo &q : all)
                    if (q.code == code && q.state != 1)
                        laterChapter = true;
                if (laterChapter)
                    continue;
                for (char &c : code)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                const std::string name = gameText("qst_" + code + "_nm");
                if (name.empty())
                    continue;
                std::vector<std::string> words;
                std::string w;
                for (const char ch : name + " ")
                {
                    if (std::isalpha(static_cast<unsigned char>(ch)))
                        w += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    else
                    {
                        if (w.size() >= 4 && w != "side" && w != "near" && w != "find" && w != "kill" && w != "save" &&
                            w != "with" && w != "from" && w != "into" && w != "edge")
                            words.push_back(w);
                        w.clear();
                    }
                }
                if (!words.empty())
                    out.push_back({name, words});
            }
            return out;
        }

        void rebuild(const Vec3 &hero)
        {
            const uint32_t head = r32(addr::kEntityPool);
            if (head != poolHead)
            {
                if (poolHead)
                    log("SCAN area change: head %08x -> %08x", poolHead, head);
                poolHead = head;
                selected = 0;
            }
            loadNames();
            std::vector<Entry> all;
            // Two chains through the pool: +0 (slot order) and +0x70 (the HUD's object list); West Moria has objects
            // on only one of them (MidQuest_Blink2 on +0x70). Every slot once.
            std::vector<uint32_t> slots;
            for (const uint32_t link : {0x00u, 0x70u})
            {
                uint32_t m = head, g2 = 0;
                while (validPtr(m) && g2++ < 2000)
                {
                    if (std::find(slots.begin(), slots.end(), m) == slots.end())
                        slots.push_back(m);
                    m = r32(m + link);
                }
            }
            for (const uint32_t n : slots)
            {
                const uint32_t nid = r32(n + 0x84);
                if (nid)
                {
                    const auto it = names.find(nid);
                    Entry e;
                    // Flag 0x80000 at +0x98: the minimap draws this object as a goal (HUD 0x1e7450 walks the pool
                    // by +0x70 and keeps the five nearest such objects, position at +0x50).
                    const bool objective = (r32(n + 0x98) & 0x80000u) != 0;
                    bool known = it != names.end() && classify(it->second, r32(n + 0x88), e);
                    if (!known && objective && it != names.end())
                        e.kind = "Цель", e.cat = kQuest, known = true;
                    if (known)
                    {
                        if (objective)
                            e.objective = true, e.kind = "Текущая цель, " + e.kind, e.cat = kQuest;
                        else if (e.kind.rfind("Метка задания", 0) == 0 && e.kind.find("выполнено") == std::string::npos)
                            e.kind += ", сейчас не цель"; // the minimap shows only the active ones (flag 0x80000)
                        e.slot = n, e.id = nid, e.checkAt = n + 0x84, e.posAt = n + 0x40, e.name = it->second;
                        e.stateAt = e.cat == kChest ? n + 0x174 : 0;
                        e.opened = e.stateAt && r32(e.stateAt) == 0;
                        e.pos = v3(e.posAt);
                        all.push_back(e);
                    }
                }
            }
            handles(all);
            storyHandles(all);
            {
                const auto quests = startedQuests();
                for (auto &e : all)
                {
                    if (e.cat != kStory)
                        continue;
                    std::string low = e.name;
                    for (char &c : low)
                        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                    size_t best = 0;
                    for (const auto &[qname, words] : quests)
                    {
                        size_t hits = 0;
                        for (const auto &w : words)
                            hits += low.find(w) != std::string::npos;
                        if (hits > best)
                            best = hits, e.quest = qname;
                    }
                    if (!e.quest.empty())
                        e.kind = "Место по заданию " + e.quest;
                }
                // Helm's Deep's markers Blink_The / _Gam / _Gim / _Leg / _Ara: the suffix begins a word of a started
                // quest's name (Speak with Theoden, Gamling, Gimli, Legolas, Aragorn): name the marker by that quest
                // (they were all just "Метка задания", 2026-11-30)
                for (auto &e : all)
                {
                    if (e.cat != kQuest || e.name.find("Blink_") == std::string::npos ||
                        e.kind.find("Метка задания") == std::string::npos || e.kind.find("Метка задания:") != std::string::npos)
                        continue;
                    std::string suf = e.name.substr(e.name.find("Blink_") + 6);
                    while (!suf.empty() && !std::isalpha(static_cast<unsigned char>(suf.back())))
                        suf.pop_back();
                    for (char &ch : suf)
                        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    if (suf.size() < 3)
                        continue;
                    for (const auto &[qname, words] : quests)
                    {
                        bool hit = false;
                        for (const auto &w : words)
                            hit = hit || w.rfind(suf, 0) == 0;
                        if (hit)
                        {
                            e.kind.replace(e.kind.find("Метка задания"), std::string("Метка задания").size(),
                                           "Метка задания: " + qname);
                            break;
                        }
                    }
                }
            }
            // What can be done now (the player 2026-11-29: hide what the game does not let him reach yet, as a
            // sighted player sees only where the game lets him go): the game's own flags first (an opened chest, a
            // quest place that is not the current goal or is finished), then one walk-flood over the level's ground.
            {
                const uint64_t mesh = collMeshKey();
                if (reachOf.empty() || gameFrame() - reachFrame > 300 || dist3(hero, reachPos) > 10.0f || mesh != reachMesh)
                {
                    std::vector<Vec3> pts;
                    std::vector<float> above;
                    for (const auto &e : all)
                        pts.push_back(e.pos), above.push_back(e.cat == kQuest ? 25.0f : 4.0f);
                    const auto t0 = std::chrono::steady_clock::now();
                    const std::vector<int8_t> r = collReach(hero, pts, above);
                    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
                    reachOf.clear();
                    for (size_t k = 0; k < all.size(); ++k)
                        reachOf[all[k].id] = r[k];
                    reachFrame = gameFrame(), reachPos = hero, reachMesh = mesh;
                    size_t no = 0;
                    for (int8_t v : r)
                        no += v == 0;
                    log("SCAN reach: %zu places, %zu with no way now (%llu ms)", r.size(), no,
                        static_cast<unsigned long long>(ms));
                }
            }
            for (auto &e : all)
            {
                const auto it = reachOf.find(e.id);
                if (e.opened)
                    e.later = "открыт";
                else if (e.kind.find("выполнено") != std::string::npos)
                    e.later = "выполнено";
                else if (e.kind.find("сейчас не цель") != std::string::npos)
                    e.later = "сейчас не цель";
                else if (it != reachOf.end() && it->second == 0)
                    e.later = "пути пока нет";
            }
            entries.clear();
            for (auto &e : all)
                if (cat == kLater ? !e.later.empty() : e.later.empty() && (cat == kAll || e.cat == cat))
                    entries.push_back(e);
            std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) {
                const bool fa = std::fabs(a.pos.y - hero.y) >= kSameFloor, fb = std::fabs(b.pos.y - hero.y) >= kSameFloor;
                (void)fa, (void)fb; // nearest first whatever the height (slopes: a chest 4 m up the path came after 129 m)
                if (a.quest.empty() != b.quest.empty())
                    return !a.quest.empty(); // steps of a started quest first (the quest journal's order of the day)
                if (a.objective != b.objective)
                    return a.objective; // the game's own current goals first
                const bool an = a.kind.find("сейчас не цель") != std::string::npos ||
                                a.kind.find("выполнено") != std::string::npos,
                           bn = b.kind.find("сейчас не цель") != std::string::npos ||
                                b.kind.find("выполнено") != std::string::npos;
                if (an != bn)
                    return !an; // inactive and finished quest places last
                if (a.opened != b.opened)
                    return !a.opened;
                return dist3(a.pos, hero) < dist3(b.pos, hero);
            });
            builtFrame = gameFrame();
            builtPos = hero;
            log("SCAN rebuild: head %08x, %zu entries in category %s", head, entries.size(), kCatNames[cat]);
        }

        // Live position and state, false when the slot holds another object now.
        bool live(const Entry &e, Vec3 &pos, bool &opened)
        {
            if (r32(e.checkAt) != e.id)
                return false;
            pos = v3(e.posAt);
            opened = e.stateAt && r32(e.stateAt) == 0;
            return true;
        }

        // The camera's heading (degrees), or the hero's facing when the camera vector is unusable.
        bool cameraHeading(float &out)
        {
            const uint32_t cam = r32(kCameraTable + 4);
            if (r8(kCameraTable + 8) != 0 && validPtr(cam))
            {
                const float fx = rf(cam + 0x10) - rf(cam), fz = rf(cam + 0x18) - rf(cam + 8);
                if (std::isfinite(fx) && std::isfinite(fz) && std::hypot(fx, fz) > 0.02f)
                {
                    out = heading(fx, fz);
                    return true;
                }
            }
            const uint32_t a = heroActor();
            if (a)
            {
                const float hx = rf(a + 0x30), hz = rf(a + 0x38); // matrix forward row
                if (std::isfinite(hx) && std::isfinite(hz) && std::hypot(hx, hz) > 0.2f)
                {
                    out = heading(hx, hz);
                    return true;
                }
            }
            return false;
        }

        const char *kSectors[8] = {"впереди", "впереди справа", "справа", "сзади справа", "сзади", "сзади слева", "слева",
                                   "впереди слева"};

        std::string phrase(const Entry &e, size_t k)
        {
            Vec3 pos;
            bool opened;
            if (!live(e, pos, opened))
                return "";
            const Vec3 hero = heroPos();
            const float dx = pos.x - hero.x, dy = pos.y - hero.y, dz = pos.z - hero.z;
            const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
            std::string s = e.kind;
            if (!e.later.empty() && e.later != "открыт")
                s += ", " + e.later;
            else if (e.later.empty() && dist3(pos, heroPos()) > 150.0f)
            {
                const auto it = reachOf.find(e.id);
                if (it == reachOf.end() || it->second < 0)
                    s += ", путь не проверен"; // past the 200 m the reach flood covers
            }
            if (opened)
                s += ", открыт";
            if (d < 1.5f)
                s += ", рядом";
            else
            {
                s += ", " + metres(d);
                float cam;
                if (cameraHeading(cam))
                {
                    // clockwise from ahead: right is -90 in heading terms
                    const float rel = wrap(cam - heading(dx, dz));
                    const int sector = static_cast<int>(std::floor((rel < 0 ? rel + 360.0f : rel) / 45.0f + 0.5f)) % 8;
                    s += ", " + std::string(kSectors[sector]);
                }
            }
            if (dy >= kSameFloor)
                s += ", выше";
            else if (dy <= -kSameFloor)
                s += ", ниже";
            s += ", " + std::to_string(k + 1) + " из " + std::to_string(entries.size());
            return s;
        }

        void speakAt(long k, const char *key)
        {
            size_t tries = 0;
            while (!entries.empty() && tries < entries.size() + 1)
            {
                const long n = static_cast<long>(entries.size());
                k = ((k % n) + n) % n;
                const Entry &e = entries[static_cast<size_t>(k)];
                const std::string text = phrase(e, static_cast<size_t>(k));
                if (!text.empty())
                {
                    selected = e.id;
                    log("SCAN key=%s id=%04x name=%s text=%s", key, e.id, e.name.c_str(), text.c_str());
                    speak(text, true);
                    return;
                }
                log("SCAN gone id=%04x name=%s", e.id, e.name.c_str());
                entries.erase(entries.begin() + k);
                ++tries;
            }
            speak("Рядом ничего нет", true);
        }

        const Entry *selectedEntry()
        {
            for (const auto &e : entries)
                if (e.id == selected)
                    return &e;
            return nullptr;
        }

        // ---- the walker ----

        struct Walk
        {
            bool on = false;
            Entry target;
            uint32_t startFrame = 0, bestFrame = 0, winFrame = 0, comboFrame = 0;
            float best = 1e9f;
            Vec3 winPos;
            float detour = 0;
            int side = 1, stuck = 0, sideFails = 0;
            bool haveStick = false;
            float stickRel = 0;     // the stick's direction relative to the camera when it was set
            // the camera as the hero's own running shows it, less the camera read from memory (fixed cameras of
            // Cam_* triggers are not the one read: by Rohan's bridge the hero ran east with the stick set west, 03:43)
            float camFix = 0;
            Vec3 fixPos{};
            uint32_t fixFrame = 0;
            bool fixHave = false;
            float stickWorld = 0;   // the world heading it was meant to walk
            std::vector<std::pair<float, float>> trail;
            uint8_t lx = 0x80, ly = 0x80;
            std::vector<Vec3> waypoints; // a route over the map of walked places, then straight
            bool collision = false;       // the route came from the collision meshes (replanned when blocked)
            bool toGoal = true;           // false: the route ends at the loaded ground's edge nearest the goal
            int replans = 0;
            uint64_t meshKey = 0;         // the collision meshes the route was planned over (zones stream in)
            uint32_t keyFrame = 0, edgeFrame = 0;
            Vec3 lastHero;                // a jump of the hero: a zone link (Trig_Teleport_7_to_8) moved him
            bool haveLast = false;
            bool via = false;             // heading for a zone trigger first, to make the game load the way on
            Vec3 viaPos;
            std::string viaName;
            std::vector<uint32_t> tried;  // zone triggers already used on this walk
            std::vector<Vec3> deadEnds;   // loaded edges where waiting brought no new ground
            uint32_t notExplore = 0;
            bool planLeg = false;         // the route is a leg of a long route (collPlan)
            float planLeft = 0;           // metres the current route leaves to the goal (0: it reaches it)      // frames in a row not free walking (state 5/6 flicker at area borders)
            int vias = 0;
        } walk;

        // A walk a battle or a film cut short: taken up again once the hero walks freely (random battles come every
        // minute or so in Eregion; the player would have to press End after each).
        bool resumePending = false;
        Entry resumeTarget;
        uint32_t resumeSince = 0, resumeAsked = 0;

        // goals reached lately (name id -> game frame): Delete skips them while another goal is shown. Helm's Deep
        // flags both sides of the armory door (Blink_Arm1 outside, Blink_Arm2 inside) and Delete went Arm1 -> Arm2 ->
        // Arm1 through the door for ever (2026-11-30 22:52).
        std::map<uint32_t, uint32_t> reachedGoals;

        void walkEnd(const std::string &text, bool interrupt = true)
        {
            if (text == "Пришли" && walk.target.objective)
                reachedGoals[walk.target.id] = gameFrame();
            log("WALK end: %s", text.c_str());
            walk.on = false;
            walk.lx = walk.ly = 0x80;
            speak(text, interrupt);
        }

        // A failed walk tries again by itself, from a fresh plan, up to three times (zones load late, a bump learned
        // a block, an edge opened): the test bot needed End pressed again and again in Moria, a player should not.
        int walkRetries = 0;         // reset when the player presses End
        bool retryPending = false;
        Entry retryTarget;
        uint32_t retrySince = 0, retryAsked = 0;

        // Ctrl+Delete: the player marks a bug during live play (the player's choice 2026-11-30: live tests instead
        // of the bot). Everything Claude needs to replay it goes into the log as one "BUG MARK" block, and in PCSX2
        // the host saves the emulator's state into access\bugs\<name>.p2s (loaded on the dev copy to repeat it).
        void bugMark()
        {
            const std::time_t now = std::time(nullptr);
            std::tm tmv{};
            localtime_s(&tmv, &now);
            char name[64];
            std::strftime(name, sizeof name, "bug_%Y%m%d_%H%M%S", &tmv);
            const Vec3 h = heroPos();
            log("BUG MARK %s ---- frame %u, mode %s, state %u, hero actor %08x at (%.2f, %.2f, %.2f), pool %08x", name,
                gameFrame(), gameMode().c_str(), r32(0x3a5294), heroActor(), h.x, h.y, h.z, r32(addr::kEntityPool));
            log("BUG MARK category %d, selected %08x, %zu entries; resume pending %d, retry pending %d, retries %d", cat,
                selected, entries.size(), resumePending ? 1 : 0, retryPending ? 1 : 0, walkRetries);
            for (size_t i = 0; i < entries.size() && i < 8; ++i)
                log("BUG MARK   entry %zu: %s (%s) at (%.1f, %.1f, %.1f)%s", i, entries[i].kind.c_str(),
                    entries[i].name.c_str(), entries[i].pos.x, entries[i].pos.y, entries[i].pos.z,
                    entries[i].id == selected ? " SELECTED" : "");
            if (walk.on || walk.target.id)
            {
                const Vec3 &g = walk.target.pos;
                log("BUG MARK walk %s to %s (%s) at (%.1f, %.1f, %.1f), %.1f m left, for %.1f s, best %.1f m", walk.on ? "ON" : "off",
                    walk.target.kind.c_str(), walk.target.name.c_str(), g.x, g.y, g.z,
                    std::hypot(g.x - h.x, g.z - h.z), (gameFrame() - walk.startFrame) / 60.0f, walk.best);
                log("BUG MARK walk stick %u,%u (world %.0f deg, rel %.0f), camFix %.0f, stuck %d, side %d/%d fails, "
                    "replans %d, collision %d, toGoal %d, planLeg %d, planLeft %.0f, via %d %s, tried %zu, dead ends %zu",
                    walk.lx, walk.ly, walk.stickWorld, walk.stickRel, walk.camFix, walk.stuck, walk.side, walk.sideFails,
                    walk.replans, walk.collision ? 1 : 0, walk.toGoal ? 1 : 0, walk.planLeg ? 1 : 0, walk.planLeft,
                    walk.via ? 1 : 0, walk.viaName.c_str(), walk.tried.size(), walk.deadEnds.size());
                std::string wp;
                for (size_t i = 0; i < walk.waypoints.size() && i < 24; ++i)
                {
                    char b[48];
                    std::snprintf(b, sizeof b, " (%.1f, %.1f, %.1f)", walk.waypoints[i].x, walk.waypoints[i].y,
                                  walk.waypoints[i].z);
                    wp += b;
                }
                log("BUG MARK waypoints %zu:%s", walk.waypoints.size(), wp.c_str());
                std::string trail;
                for (size_t i = walk.trail.size() > 20 ? walk.trail.size() - 20 : 0; i < walk.trail.size(); ++i)
                {
                    char b[32];
                    std::snprintf(b, sizeof b, " (%.1f, %.1f)", walk.trail[i].first, walk.trail[i].second);
                    trail += b;
                }
                log("BUG MARK trail (last 20):%s", trail.c_str());
            }
            else
                log("BUG MARK no walk");
            if (canSaveState() && host->save_state(name))
            {
                log("BUG MARK savestate requested: bugs\\%s.p2s", name);
                speak("Отметка ошибки сделана, сохраняю состояние игры", true);
            }
            else
                speak("Отметка ошибки сделана", true);
        }

        // F9: the fights the port never starts by itself. The Watcher in the Water at Moria's West Gate is a danger
        // zone fight, and the port never enters danger zones (port notes; its author started Enc27_WatcherBattle by
        // debug too): without it chapter 1 cannot go on. The game's own StartEncounter 0x17f040(record id) as the
        // main loop's next call, as tta_debug.cpp does (proven on the test copy 2026-11-28: the fight, then West
        // Moria loaded). Only by the gate, in free walking.
        void storyFight()
        {
            loadNames();
            uint32_t id = 0;
            for (const auto &[i, n] : names)
                if (n == "Enc27_WatcherBattle")
                    id = i;
            if (!id)
            {
                speak("Здесь нет боя, который нужно запускать", true);
                return;
            }
            if (gameMode() != "explore" || !canRequestCall())
            {
                speak("Сейчас недоступно", true);
                return;
            }
            // by the gate: within 40 m of MapBlink_WesMoria (92.8, 78.3 in Eregion)
            const Vec3 hero = heroPos();
            bool near = false;
            uint32_t n = r32(addr::kEntityPool), guard = 0;
            while (validPtr(n) && guard++ < 2000)
            {
                const auto it = names.find(r32(n + 0x84));
                if (it != names.end() && it->second == "MapBlink_WesMoria")
                    near = std::hypot(rf(n + 0x40) - hero.x, rf(n + 0x48) - hero.z) < 40.0f;
                n = r32(n);
            }
            if (!near)
            {
                speak("Это работает только у Западных ворот Мории. Подойдите к ним", true);
                return;
            }
            const uint32_t args[1] = {id};
            if (host->request_call(0x17f040u, args, 1) == 0)
            {
                speak("Не удалось, попробуйте ещё раз", true);
                return;
            }
            walk.on = false;
            log("STORY fight Enc27_WatcherBattle %u started (StartEncounter 0x17f040)", id);
            speak("Бой", true);
        }

        void walkFailed(const std::string &text)
        {
            if (walkRetries < 3)
            {
                ++walkRetries;
                log("WALK retry %d after: %s", walkRetries, text.c_str());
                retryPending = true;
                retryTarget = walk.target;
                retrySince = 0;
                retryAsked = gameFrame();
                walkEnd("Пробую ещё раз", false);
                return;
            }
            walkEnd(text);
        }

        void setStick(float rel)
        {
            const float r = rel * kPi / 180.0f;
            walk.lx = static_cast<uint8_t>(std::clamp(128.0f - std::sin(r) * 127.0f, 0.0f, 255.0f));
            walk.ly = static_cast<uint8_t>(std::clamp(128.0f - std::cos(r) * 127.0f, 0.0f, 255.0f));
        }

        // At the edge of the loaded ground with no new zone coming: walk through a zone trigger on the loaded ground,
        // the one whose way there plus the straight line on to the goal is shortest (the edge nearest the goal is not
        // always where the level loads the next zone: Caradhras, test copy 2026-11-28). True when a way was found.
        bool viaTrigger(const Vec3 &hero, const Vec3 &goal)
        {
            if (walk.vias >= 10)
                return false;
            struct Cand
            {
                float guess;
                ZoneTrig t;
            };
            std::vector<Cand> cands;
            for (const ZoneTrig &t : zoneTriggers())
            {
                if (std::find(walk.tried.begin(), walk.tried.end(), t.id) != walk.tried.end())
                    continue;
                const float here = std::hypot(t.pos.x - hero.x, t.pos.z - hero.z);
                if (here < 2.0f || here > 250.0f)
                    continue;
                float fy;
                if (!collFloorUnder({t.pos.x, t.pos.y + 1.0f, t.pos.z}, 6.0f, fy))
                    continue; // not on the loaded ground
                cands.push_back({here + std::hypot(goal.x - t.pos.x, goal.z - t.pos.z), t});
            }
            std::sort(cands.begin(), cands.end(), [](const Cand &a, const Cand &b) { return a.guess < b.guess; });
            float bestScore = 1e9f;
            CollPlan best;
            int pick = -1;
            for (size_t k = 0; k < cands.size() && k < 6; ++k)
            {
                std::string why;
                CollPlan p = collPlan(hero, cands[k].t.pos, why);
                if (!p.toGoal)
                    continue;
                float len = 0;
                Vec3 from = hero;
                for (const Vec3 &w : p.route)
                    len += std::hypot(w.x - from.x, w.z - from.z), from = w;
                const float score = len + std::hypot(goal.x - cands[k].t.pos.x, goal.z - cands[k].t.pos.z);
                log("WALK via candidate %s: %.0f m there, score %.0f", cands[k].t.name.c_str(), len, score);
                if (score < bestScore)
                    bestScore = score, best = std::move(p), pick = static_cast<int>(k);
            }
            if (pick < 0)
                return false;
            const ZoneTrig &t = cands[static_cast<size_t>(pick)].t;
            walk.tried.push_back(t.id);
            ++walk.vias;
            walk.via = true;
            walk.viaPos = t.pos;
            walk.viaName = t.name;
            walk.waypoints = std::move(best.route);
            walk.toGoal = true;
            walk.edgeFrame = 0;
            walk.detour = 0;
            log("WALK via %s at %.1f %.1f, score %.0f", t.name.c_str(), t.pos.x, t.pos.z, bestScore);
            return true;
        }

        void walkStartTo(const Entry *e);
        bool teleportTo(const Vec3 &p);
        void startHead(float degrees, uint32_t frames);

        // The planner's start pocket: "nothing nearer ... N cells" with a handful of cells, though the hero can walk
        // (Snowbourne winch, test copy 07:58: 5 cells by GateWinch6, a stick push toward the goal walked out and the
        // plan then gave 96 waypoints). A short push at the goal, then the walk again; three per target at most.
        bool nudgeOutOfPocket(const std::string &why, const Entry &target, const Vec3 &hero, const Vec3 &goal)
        {
            const size_t at = why.find(" cells");
            if (at == std::string::npos)
                return false;
            size_t b = at;
            while (b > 0 && std::isdigit(static_cast<unsigned char>(why[b - 1])))
                --b;
            const int cells = std::atoi(why.c_str() + b);
            // per target name and place: trigger entries all carry id 0 (09:01 the limit was spent on earlier
            // triggers and the hero stayed in a 9-cell pocket)
            static std::string forName;
            static Vec3 forPos{};
            static uint32_t count = 0;
            if (target.name != forName || std::hypot(hero.x - forPos.x, hero.z - forPos.z) > 5.0f)
                forName = target.name, forPos = hero, count = 0;
            if (cells >= 30 || count >= 3)
                return false;
            ++count;
            const float deg = std::atan2(goal.x - hero.x, goal.z - hero.z) * 180.0f / kPi;
            log("WALK start pocket (%d cells) at %.1f %.1f: push %.0f degrees, try %u", cells, hero.x, hero.z, deg, count);
            startHead(deg, 90);
            return true;
        }

        // The hero under the ground (Rohan village 07:25: he stood in the river water 4.6 m under the village mesh and
        // could not move at all): a floor over him, or over a spot up to 5 m around, lifts him onto it.
        bool liftOntoFloor(const Vec3 &h)
        {
            if (!canTeleport())
                return false;
            for (float r : {0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f})
                for (int k = 0; k < (r == 0.0f ? 1 : 8); ++k)
                {
                    const float a = static_cast<float>(k) * 0.785398f;
                    const Vec3 at{h.x + r * std::cos(a), h.y + 10.0f, h.z + r * std::sin(a)};
                    float fy;
                    if (collFloorUnder(at, 9.5f, fy) && fy > h.y + 1.0f)
                    {
                        log("WALK hero under the ground at %.1f %.1f %.1f: lift onto the floor at %.1f %.1f %.1f", h.x,
                            h.y, h.z, at.x, fy, at.z);
                        return teleportTo({at.x, fy + 0.5f, at.z});
                    }
                }
            return false;
        }

        void walkStart() { walkStartTo(selectedEntry()); }

        void walkStartTo(const Entry *e)
        {
            resumePending = false;
            if (!e)
            {
                speak("Сначала выберите цель сканером", true);
                return;
            }
            if (gameMode() != "explore")
            {
                speak("Сейчас недоступно", true);
                return;
            }
            walk = {};
            walk.on = true;
            walk.target = *e;
            walk.startFrame = walk.bestFrame = walk.winFrame = gameFrame();
            walk.winPos = heroPos();
            walk.trail = {{walk.winPos.x, walk.winPos.z}};
            Vec3 goal;
            bool opened;
            std::string how = "straight";
            // blocks learned by bumping stay while the target stays (retries and new tries at the same goal went the
            // same blocked way again, East Moria 03:50); a new target starts clean
            static uint32_t blocksFor = 0;
            if (e && e->id != blocksFor)
            {
                navmapClearBlocks();
                blocksFor = e->id;
            }
            float left = 0;
            if (live(*e, goal, opened))
            {
                {
                    std::vector<Vec3> links;
                    for (const ZoneTrig &t : zoneTriggers())
                        if (t.name.find("Teleport") != std::string::npos)
                            links.push_back(t.pos);
                    collSetLinkZones(links);
                    const std::vector<TrigBox> boxes = triggerBoxes();
                    collSetTriggerBoxes(boxes);
                    log("WALK %zu trigger boxes", boxes.size());
                }
                // The game's collision meshes are all the ground there is (NOTEBOOK: Havok world): plan over them only.
                // Straight walking is kept for places with no mesh under the hero (none seen yet).
                std::string why;
                const CollPlan plan = collPlan(walk.winPos, goal, why);
                log("WALK collision route: %s", why.c_str());
                walk.meshKey = collMeshKey();
                walk.keyFrame = gameFrame();
                if (!plan.route.empty() || (plan.toGoal && why.rfind("to the goal", 0) == 0))
                {
                    how = plan.toGoal ? "collision" : "edge";
                    walk.collision = true;
                    walk.toGoal = plan.toGoal;
                    walk.planLeft = plan.left;
                    walk.planLeg = plan.leg;
                    walk.waypoints = plan.route;
                    left = plan.left;
                }
                else if (why.rfind("no floor under", 0) == 0)
                {
                    // No collision under the hero: open ground the game keeps him on at his height (the Plains of
                    // Rohan between the stage start and the village have no mesh at all, test copy 07:17; teleports
                    // only land on loaded ground). Walk straight at the goal; planning starts again as soon as a
                    // mesh is under him (walkFrame).
                    if (liftOntoFloor(walk.winPos))
                    {
                        // walk on once he stands on it (the resume after a battle or a message)
                        walk.on = false;
                        resumePending = true;
                        resumeTarget = walk.target;
                        resumeSince = 0;
                        resumeAsked = gameFrame();
                        speak("Герой под землёй, поднимаю наверх и иду дальше", true);
                        return;
                    }
                    log("WALK no floor under the hero (%s): straight at the goal", why.c_str());
                    walk.keyFrame = gameFrame();
                }
                else if (why.rfind("nothing nearer", 0) == 0 && nudgeOutOfPocket(why, walk.target, walk.winPos, goal))
                {
                    walk.on = false;
                    resumePending = true;
                    resumeTarget = walk.target;
                    resumeSince = 0;
                    resumeAsked = gameFrame();
                    return;
                }
                else if (why.rfind("nothing nearer", 0) == 0 && viaTrigger(walk.winPos, goal))
                {
                    how = "via";
                    walk.collision = true;
                }
                else if (why.rfind("nothing nearer", 0) == 0)
                {
                    // as at a loaded edge: wait for a zone, then other edges (dead ends remembered)
                    how = "edge";
                    walk.collision = true;
                    walk.toGoal = false;
                }
            }
            float length = 0;
            Vec3 from = walk.winPos;
            for (const Vec3 &w : walk.waypoints)
                length += std::hypot(w.x - from.x, w.z - from.z), from = w;
            log("WALK start to %s (%s), %s, %zu waypoints, %.0f m", e->kind.c_str(), e->name.c_str(), how.c_str(),
                walk.waypoints.size(), length);
            if (how == "straight")
                speak("Иду напрямую: " + e->kind, true);
            else if (how == "via")
                speak("Иду: " + e->kind + ", сначала к переходу в следующую часть карты, " + metres(length), true);
            else if (how == "edge")
                speak("Иду: " + e->kind + ", путь " + metres(length) + ", дальше дорога ещё не загружена", true);
            else
                speak("Иду: " + e->kind + ", путь " + metres(length), true);
            (void)left;
        }

        void walkFrame()
        {
            if (!walk.on)
                return;
            const uint32_t now = gameFrame();
            const std::string mode = gameMode();
            Vec3 goal;
            bool opened;
            const bool alive = live(walk.target, goal, opened);
            const Vec3 hero = heroPos();
            if (mode == "message")
            {
                const bool near = alive && std::hypot(goal.x - hero.x, goal.z - hero.z) < 5.0f;
                if (!near)
                {
                    // a tip or a notice on the way: go on by itself once it is closed, as after a battle
                    resumePending = true;
                    resumeTarget = walk.target;
                    resumeSince = 0;
                    resumeAsked = now;
                }
                walkEnd(near ? "Почти пришли" : "Пауза: сообщение, продолжу после", false);
                return;
            }
            if (mode != "explore" && ++walk.notExplore < 20)
            {
                walk.lx = walk.ly = 0x80; // a flicker of the state at an area border (Moria 00:35): hold, do not end
                return;
            }
            if (mode == "explore")
                walk.notExplore = 0;
            if (mode != "explore")
            {
                resumePending = true;
                resumeTarget = walk.target;
                resumeSince = 0;
                resumeAsked = now;
                walkEnd("Ходьба прервана, продолжу после");
                return;
            }
            if (!alive)
            {
                walkEnd("Цель пропала");
                return;
            }
            collWatchLinks(hero);
            const float dGoal = std::hypot(goal.x - hero.x, goal.z - hero.z);
            if (walk.haveLast && std::hypot(hero.x - walk.lastHero.x, hero.z - walk.lastHero.z) > 10.0f)
            {
                // A zone link carried the hero on (it fades, then he stands at the far end): plan from there, and
                // remember the link for later routes (both ways once both were seen).
                {
                    static std::vector<std::pair<Vec3, Vec3>> pairs;
                    bool known = false;
                    for (const auto &[a, b] : pairs)
                        known = known || std::hypot(a.x - walk.lastHero.x, a.z - walk.lastHero.z) < 2.0f;
                    if (!known)
                    {
                        pairs.push_back({walk.lastHero, hero});
                        if (pairs.size() > 64)
                            pairs.erase(pairs.begin());
                        collSetLinkPairs(pairs);
                        collLearnLink(walk.lastHero, hero); // into the level's links file for later walks and sessions
                        log("WALK learned zone link %.1f %.1f -> %.1f %.1f", walk.lastHero.x, walk.lastHero.z, hero.x, hero.z);
                    }
                }
                std::string why;
                CollPlan again = collPlan(hero, goal, why, walk.deadEnds);
                log("WALK zone link: %.1f %.1f -> %.1f %.1f, plan again: %s", walk.lastHero.x, walk.lastHero.z, hero.x,
                    hero.z, why.c_str());
                walk.via = false;
                walk.waypoints = std::move(again.route);
                walk.toGoal = again.toGoal;
                walk.planLeft = again.left;
                    walk.planLeg = again.leg;
                walk.meshKey = collMeshKey();
                walk.edgeFrame = 0;
                walk.detour = 0;
                walk.best = dGoal;
                walk.bestFrame = now;
                walk.winPos = hero;
                walk.winFrame = now;
            }
            walk.lastHero = hero;
            walk.haveLast = true;
            // over the goal on another floor (Helm's Deep, the hall over Gamling's room) is not there yet while the
            // route still goes on
            // over the goal on another floor (Helm's Deep, the hall over Gamling's room) only when the plan itself said
            // the goal's floor cannot be reached (toGoal false); a route to the goal's floor goes on
            if (dGoal < 1.5f && (std::fabs(hero.y - goal.y) < 4.0f || (walk.waypoints.empty() && !walk.toGoal)))
            {
                walkEnd("Пришли");
                return;
            }
            // The game took the place as reached: the minimap's goal flag (0x80000 at +0x98) went off near it (the Elf
            // Outpost marker: "Quest Journal updated" at the door, then 80 s of fumbling 3 m short, 2026-11-30 16:53),
            // or the marker stands where nobody can (furniture): 3 m short with no route left and no progress for 3 s.
            // within 4 m only: Helm's Deep's flags blink off while the hero passes a door, and Blink_Bak1 "arrived"
            // 9.8 m short (2026-11-30 23:24)
            if (walk.target.objective && walk.target.slot && dGoal < 4.0f && std::fabs(hero.y - goal.y) < 4.0f &&
                !(r32(walk.target.slot + 0x98) & 0x80000u))
            {
                log("WALK the game no longer marks %s as the goal, %.1f m away", walk.target.name.c_str(), dGoal);
                walkEnd("Пришли");
                return;
            }
            if (dGoal < 3.0f && walk.waypoints.empty() && now - walk.bestFrame > 180)
            {
                log("WALK %.1f m short and no closer for 3 s: arrived", dGoal);
                walkEnd("Пришли");
                return;
            }
            if (dGoal < walk.best - 0.5f)
                walk.best = dGoal, walk.bestFrame = now;
            else if (now - walk.bestFrame > static_cast<uint32_t>((20 + 2 * walk.waypoints.size()) * 60))
            {
                walkFailed("Не могу пройти, осталось " + metres(dGoal) + ". Ctrl+End, телепорт");
                return;
            }
            if (now - walk.startFrame > 300 * 60)
            {
                walkEnd("Слишком долго, остановка");
                return;
            }
            // A wall: under 0.25 m walked in 0.4 s bends the heading 45 degrees to one side, up to 135, then the other.
            if (now - walk.winFrame >= 24)
            {
                const float moved = std::hypot(hero.x - walk.winPos.x, hero.z - walk.winPos.z);
                if (moved >= 0.25f)
                {
                    walk.stuck = 0;
                    const float back = std::min(15.0f, std::fabs(walk.detour));
                    walk.detour -= walk.detour > 0 ? back : -back;
                    if (walk.detour == 0)
                        walk.sideFails = 0;
                }
                else if (walk.collision && walk.replans < 25 && !walk.waypoints.empty())
                {
                    // Blocked on a route: something the meshes do not show stands ahead. Learn it (the cells a metre
                    // ahead toward the next waypoint) and plan again from here.
                    const Vec3 &w = walk.waypoints.front();
                    const float d = std::max(0.01f, std::hypot(w.x - hero.x, w.z - hero.z));
                    const float ux = (w.x - hero.x) / d, uz = (w.z - hero.z) / d;
                    for (float ahead : {0.8f, 1.3f})
                        for (float side : {-0.5f, 0.0f, 0.5f})
                            navmapBlock(hero.x + ux * ahead - uz * side, hero.z + uz * ahead + ux * side);
                    std::string why;
                    // toward the zone trigger while one is the aim (planning to the goal there gave the dead edge again)
                    CollPlan again = collPlan(hero, walk.via ? walk.viaPos : goal, why, walk.via ? std::vector<Vec3>{} : walk.deadEnds);
                    ++walk.replans;
                    log("WALK blocked at %.1f %.1f, replan %d%s: %s", hero.x, hero.z, walk.replans,
                        walk.via ? " to the trigger" : "", why.c_str());
                    if (again.route.empty())
                    {
                        // nowhere nearer from here: treat it as a loaded edge (wait for a zone, other edges, zone
                        // triggers) instead of giving up at once (Moria 00:23: ended 14 s into a 178 m walk)
                        walk.via = false;
                        walk.waypoints.clear();
                        walk.toGoal = false;
                        walk.edgeFrame = 0;
                        walk.bestFrame = now;
                        return;
                    }
                    if (walk.via)
                        again.toGoal = true; // the route ends at the trigger
                    // Blocked again and again (Rohan's Warg cave: its steep rock walls pass the planner's slope rule,
                    // 22 replans at 00:39): from the 6th, the trail the hero really walked toward the plan's end, when
                    // the walked map has one that brings him closer (navmapRoute over walked places).
                    if (walk.replans >= 6 && !again.route.empty())
                    {
                        const Vec3 aim = again.route.back();
                        std::vector<Vec3> trail = navmapRoute(hero, aim);
                        if (!trail.empty() && std::hypot(trail.back().x - aim.x, trail.back().z - aim.z) + 3.0f <
                                                  std::hypot(hero.x - aim.x, hero.z - aim.z))
                        {
                            log("WALK walked trail: %zu points toward %.1f %.1f", trail.size(), aim.x, aim.z);
                            again.route = std::move(trail);
                            again.route.push_back(aim);
                        }
                    }
                    walk.waypoints = std::move(again.route);
                    walk.toGoal = again.toGoal;
                    walk.planLeft = again.left;
                    walk.planLeg = again.leg;
                    walk.detour = 0;
                    walk.bestFrame = now;
                }
                else
                {
                    ++walk.stuck;
                    if (std::fabs(walk.detour) >= 135.0f)
                        walk.side = -walk.side, walk.detour = 0, ++walk.sideFails;
                    else
                        walk.detour += 45.0f * static_cast<float>(walk.side);
                    if (walk.stuck >= 16 || walk.sideFails >= 4)
                    {
                        walkFailed("Застрял, осталось " + metres(dGoal) + ". Ctrl+End, телепорт");
                        return;
                    }
                }
                log("WALK at %.1f %.1f goal %.1f m moved %.2f detour %.0f stick %u %u", hero.x, hero.z, dGoal, moved,
                    walk.detour, walk.lx, walk.ly);
                walk.winFrame = now;
                walk.winPos = hero;
            }
            // The next point to head for: waypoints reached (1.2 m) are dropped, and the last one when the hero is
            // already nearer the goal than it is.
            while (!walk.waypoints.empty())
            {
                const Vec3 &w = walk.waypoints.front();
                const float dw = std::hypot(w.x - hero.x, w.z - hero.z);
                const Vec3 &end = walk.via ? walk.viaPos : goal;
                // only on the waypoint's own floor: Helm's Deep's armory room lies under the hall, and walking the hall
                // over it dropped the room's waypoints and said "Пришли" 6 m over Gamling's marker (23:06)
                const bool sameFloor = std::fabs(w.y - hero.y) < 2.5f;
                const bool lastPast = sameFloor && walk.waypoints.size() == 1 &&
                                      std::hypot(end.x - hero.x, end.z - hero.z) < std::hypot(end.x - w.x, end.z - w.z) - 0.5f;
                if ((dw >= 1.2f || !sameFloor) && !lastPast)
                    break;
                walk.waypoints.erase(walk.waypoints.begin());
                walk.bestFrame = now; // progress along the route counts
            }
            // Zones stream in as the hero walks through the level's triggers: new meshes give a better (or a longer)
            // route, so plan again over them. At the loaded edge, wait a few seconds for the next zone.
            // walking straight over open ground: plan over the meshes again once one is under the hero
            if (!walk.collision && now - walk.keyFrame >= 120)
            {
                walk.keyFrame = now;
                if (collOnGround(hero))
                {
                    const Entry target = walk.target;
                    log("WALK ground under the hero again at %.1f %.1f: plan", hero.x, hero.z);
                    walkStartTo(&target);
                    return;
                }
            }
            if (walk.collision && now - walk.keyFrame >= 60)
            {
                walk.keyFrame = now;
                const uint64_t key = collMeshKey();
                if (key != walk.meshKey)
                {
                    walk.meshKey = key;
                    navmapClearBlocks(); // a ledge learned at an unloaded zone's edge is ground now
                    std::string why;
                    CollPlan again = collPlan(hero, goal, why, walk.deadEnds);
                    log("WALK zones changed at %.1f %.1f, plan again: %s", hero.x, hero.z, why.c_str());
                    // On the way to a zone trigger, keep going unless the new ground leads clearly nearer the goal
                    // (zones come and go as the hero walks; each change sent him back to the dead edge, 18:10).
                    // ...and a new edge must leave clearly less to go than the route in hand: zones flickering as the
                    // hero walks sent him to and fro between two edges (West Moria 01:03)
                    const bool better = again.toGoal ||
                                        (!walk.via && (walk.toGoal == false ? again.left < walk.planLeft - 5.0f : false)) ||
                                        (walk.via && again.left < dGoal - 15.0f) || walk.waypoints.empty();
                    if (better && (!again.route.empty() || again.toGoal))
                    {
                        walk.via = false;
                        walk.waypoints = std::move(again.route);
                        walk.toGoal = again.toGoal;
                        walk.planLeft = again.left;
                    walk.planLeg = again.leg;
                        walk.edgeFrame = 0;
                        walk.detour = 0;
                        walk.bestFrame = now;
                    }
                }
            }
            if (walk.via && (walk.waypoints.empty() || std::hypot(walk.viaPos.x - hero.x, walk.viaPos.z - hero.z) < 1.5f))
            {
                walk.via = false;
                std::string why;
                CollPlan again = collPlan(hero, goal, why, walk.deadEnds);
                log("WALK through %s, plan on: %s", walk.viaName.c_str(), why.c_str());
                walk.waypoints = std::move(again.route);
                walk.toGoal = again.toGoal;
                walk.planLeft = again.left;
                    walk.planLeg = again.leg;
                walk.meshKey = collMeshKey();
                walk.edgeFrame = 0;
                walk.bestFrame = now;
                if (walk.waypoints.empty() && !walk.toGoal)
                {
                    // nothing nearer from the trigger: another trigger or another edge, without waiting here
                    if (!viaTrigger(hero, goal))
                    {
                        std::string why2;
                        CollPlan next = collPlan(hero, goal, why2, walk.deadEnds);
                        if (next.route.empty() && !next.toGoal)
                        {
                            walkFailed("Дальше дороги пока нет, до цели " + metres(dGoal) + ". Ctrl+End, телепорт");
                            return;
                        }
                        walk.waypoints = std::move(next.route);
                        walk.toGoal = next.toGoal;
                        walk.planLeft = next.left;
                    walk.planLeg = next.leg;
                    }
                }
            }
            if (walk.collision && !walk.toGoal && walk.waypoints.empty() && walk.planLeg)
            {
                // the same leg again and again without the hero moving: give it up (the edge logic below)
                static Vec3 legAt;
                static int legSame = 0;
                legSame = std::hypot(hero.x - legAt.x, hero.z - legAt.z) < 0.7f ? legSame + 1 : 0;
                legAt = hero;
                if (legSame >= 4)
                    walk.planLeg = false;
            }
            if (walk.collision && !walk.toGoal && walk.waypoints.empty() && walk.planLeg)
            {
                // the end of a long route's leg: the next leg at once (no waiting for a zone here)
                std::string why;
                CollPlan nx = collPlan(hero, goal, why, walk.deadEnds);
                log("WALK next leg at %.1f %.1f: %s", hero.x, hero.z, why.c_str());
                walk.planLeg = nx.leg;
                if (!nx.route.empty() || nx.toGoal)
                {
                    walk.waypoints = std::move(nx.route);
                    walk.toGoal = nx.toGoal;
                    walk.planLeft = nx.left;
                    walk.bestFrame = now;
                    walk.edgeFrame = 0;
                    return;
                }
            }
            if (walk.collision && !walk.toGoal && walk.waypoints.empty())
            {
                if (!walk.edgeFrame)
                {
                    walk.edgeFrame = now;
                    log("WALK at the loaded edge %.1f %.1f, %.0f m to the goal: waiting for the next zone", hero.x,
                        hero.z, dGoal);
                }
                walk.lx = walk.ly = 0x80;
                walk.bestFrame = now;
                if (now - walk.edgeFrame > 4 * 60)
                {
                    // A dead end: remember it and try the next best edge of the loaded ground, then zone triggers.
                    walk.deadEnds.push_back(hero);
                    std::string why;
                    CollPlan next = walk.deadEnds.size() <= 8 ? collPlan(hero, goal, why, walk.deadEnds) : CollPlan{};
                    log("WALK dead end %zu at %.1f %.1f, next: %s", walk.deadEnds.size(), hero.x, hero.z, why.c_str());
                    if (!next.route.empty() || next.toGoal)
                    {
                        walk.waypoints = std::move(next.route);
                        walk.toGoal = next.toGoal;
                        walk.planLeft = next.left;
                    walk.planLeg = next.leg;
                        walk.edgeFrame = 0;
                        walk.detour = 0;
                        walk.bestFrame = now;
                    }
                    else if (!viaTrigger(hero, goal))
                        walkFailed("Дальше дороги пока нет, до цели " + metres(dGoal) + ". Ctrl+End, телепорт");
                }
                return;
            }
            const Vec3 aim = walk.waypoints.empty() ? (walk.via ? walk.viaPos : goal) : walk.waypoints.front();
            const float want = heading(aim.x - hero.x, aim.z - hero.z) + walk.detour;
            // The stick is camera-relative and the camera swings after the hero: steer from the camera as it is now,
            // every 3 frames (a stick held still while the camera turned walked him in circles, test 2026-11-28).
            // Every 6 frames: running at full speed, the way the hero went is where the stick sends him; a gap of
            // 30 degrees or more from where it was meant to send him corrects the camera (half of it each time).
            // OFF since 2026-11-30 16:50 (dev PCSX2, XInput stick): by a wall the hero slides sideways, which this
            // took for a wrong camera; the correction swung +-70 degrees every 0.2 s and kept him 65 s at the Elf
            // Outpost door (log 16:46:30-16:47:37). Kept for a later, wall-aware try.
            constexpr bool kCamFixFromRunning = false;
            if (kCamFixFromRunning && (!walk.fixHave || now - walk.fixFrame >= 6))
            {
                if (walk.fixHave && walk.haveStick && now - walk.fixFrame <= 12)
                {
                    const float mx = hero.x - walk.fixPos.x, mz = hero.z - walk.fixPos.z;
                    const float fullSpeed = 0.06f * static_cast<float>(now - walk.fixFrame); // ~3.6 m/s and up
                    if (std::hypot(mx, mz) >= fullSpeed && std::hypot(mx, mz) < 3.0f)
                    {
                        const float err = wrap(heading(mx, mz) - walk.stickWorld);
                        if (std::fabs(err) >= 30.0f)
                        {
                            walk.camFix = wrap(walk.camFix + 0.5f * err);
                            log("WALK the hero ran %.0f degrees off the stick: camera corrected by %.0f", err, walk.camFix);
                        }
                    }
                }
                walk.fixPos = hero;
                walk.fixFrame = now;
                walk.fixHave = true;
            }
            if (!walk.haveStick || now - walk.comboFrame >= 3)
            {
                float cam;
                if (!cameraHeading(cam))
                    cam = want;
                cam = wrap(cam + walk.camFix);
                walk.stickRel = wrap(want - cam);
                walk.stickWorld = want;
                setStick(walk.stickRel);
                walk.haveStick = true;
                walk.comboFrame = now;
            }
            walk.trail.emplace_back(hero.x, hero.z);
            if (walk.trail.size() > 15)
                walk.trail.erase(walk.trail.begin());
        }

        // ---- teleport ----

        // The explorer's steering (dev server): walk toward a world heading until a game frame.
        float headWant = 0;
        uint32_t headUntil = 0;
        void startHead(float degrees, uint32_t frames)
        {
            headWant = degrees;
            headUntil = gameFrame() + frames;
        }
        uint8_t headLx = 0x80, headLy = 0x80;

        bool haveBack = false;
        Vec3 backPos;
        struct Settle
        {
            bool on = false;
            uint32_t frame = 0;
            Vec3 from, place, goal;
            std::string name;
            uint32_t faceUntil = 0;
            uint8_t lx = 0x80, ly = 0x80;
        } settle;

        bool teleportTo(const Vec3 &p)
        {
            const uint32_t actor = heroActor();
            if (!actor)
                return false;
            if (!canRequestCall() && canWriteMem())
            {
                // PCSX2 (no calls into the emulated game): the hero's physics body position moves him on the next
                // frame. Its address differs per level (Eregion 0x4d8260, Moria 0x51a2d0, both proven by writes);
                // both are *(*(actor + 0x138) + 0x30) + 0xB0 (snapshot ui_ber2 and live in Moria 2026-11-30 21:0x).
                const uint32_t obj = r32(actor + 0x138), body = validPtr(obj) ? r32(obj + 0x30) : 0;
                if (!validPtr(body))
                {
                    log("TELEPORT no physics body (actor %08x +0x138 %08x)", actor, obj);
                    return false;
                }
                const float xyz[3] = {p.x, p.y, p.z};
                log("TELEPORT write %08x (body %08x)", body + 0xb0, body);
                return host->write_mem(body + 0xb0, xyz, sizeof xyz) != 0;
            }
            if (!canRequestCall())
                return false;
            // TeleportActor reads the position before it writes it back to +0x40 and +0x50: +0x50 can hold it.
            wf(actor + 0x50, p.x);
            wf(actor + 0x54, p.y);
            wf(actor + 0x58, p.z);
            const uint32_t args[3] = {actor, actor + 0x50, 1};
            return host->request_call(addr::kTeleport, args, 3) != 0; // runs as the main loop's next call
        }

        void teleport()
        {
            const Entry *e = selectedEntry();
            if (!e)
            {
                speak("Сначала выберите цель сканером", true);
                return;
            }
            if (gameMode() != "explore")
            {
                speak("Сейчас недоступно", true);
                return;
            }
            Vec3 goal;
            bool opened;
            if (!live(*e, goal, opened))
            {
                speak("Цель пропала", true);
                return;
            }
            walk.on = false;
            const Vec3 start = heroPos();
            const float d = std::hypot(start.x - goal.x, start.z - goal.z);
            if (d < 1.8f)
            {
                speak("Цель уже рядом", true);
                return;
            }
            const float ux = (start.x - goal.x) / d, uz = (start.z - goal.z) / d;
            Vec3 place{goal.x + ux * 1.3f, goal.y, goal.z + uz * 1.3f};
            // Only onto loaded ground: off the meshes there is none and the hero would hang in a void (NOTEBOOK: Havok
            // world). Half a metre over the floor: the game drops him onto it.
            float floorY;
            if (!collFloorUnder(place, 30.0f, floorY))
            {
                log("TELEPORT refused: no loaded ground at %.1f %.1f", place.x, place.z);
                speak("Туда пока нельзя: эта часть карты ещё не загружена. Подойдите ближе клавишей End", true);
                return;
            }
            place.y = floorY + 0.5f;
            if (!canTeleport())
            {
                speak("Телепорт заработает после перезапуска игры", true);
                return;
            }
            if (!teleportTo(place))
            {
                log("TELEPORT call refused (another call queued)");
                speak("Телепорт не удался", true);
                return;
            }
            settle = {};
            settle.on = true;
            settle.frame = gameFrame();
            settle.from = start, settle.place = place, settle.goal = goal, settle.name = e->kind;
            log("TELEPORT %s from %.1f %.1f %.1f to %.1f %.1f %.1f", e->name.c_str(), start.x, start.y, start.z, place.x,
                place.y, place.z);
        }

        void settleFrame()
        {
            if (!settle.on)
                return;
            const uint32_t now = gameFrame();
            if (settle.faceUntil)
            {
                if (now >= settle.faceUntil)
                    settle = {};
                return;
            }
            if (now - settle.frame < 72)
                return;
            const Vec3 p = heroPos();
            const bool bad = !std::isfinite(p.x) || p.y < settle.place.y - 6.0f ||
                             std::hypot(p.x - settle.place.x, p.z - settle.place.z) > 4.0f;
            log("TELEPORT settled at %.1f %.1f %.1f%s", p.x, p.y, p.z, bad ? ", put back" : "");
            if (bad)
            {
                teleportTo(settle.from);
                settle = {};
                speak("Телепорт не удался, вернул на место", true);
                return;
            }
            haveBack = true;
            backPos = settle.from;
            // A short push of the stick toward the goal turns the hero to face it.
            float cam;
            if (cameraHeading(cam))
            {
                const float rel = wrap(heading(settle.goal.x - p.x, settle.goal.z - p.z) - cam), r = rel * kPi / 180.0f;
                settle.lx = static_cast<uint8_t>(std::clamp(128.0f - std::sin(r) * 127.0f, 0.0f, 255.0f));
                settle.ly = static_cast<uint8_t>(std::clamp(128.0f - std::cos(r) * 127.0f, 0.0f, 255.0f));
                settle.faceUntil = now + 9;
            }
            else
                settle = {};
            speak("Телепорт: " + settle.name + " рядом", true);
        }

        void teleportBack()
        {
            if (!haveBack)
            {
                speak("Возвращаться некуда", true);
                return;
            }
            if (gameMode() != "explore")
            {
                speak("Сейчас недоступно", true);
                return;
            }
            walk.on = false;
            float floorY;
            if (!collFloorUnder({backPos.x, backPos.y + 1.0f, backPos.z}, 4.0f, floorY))
            {
                // the zones there were dropped while the hero walked away: he would hang in the void
                log("TELEPORT back refused: no loaded ground at %.1f %.1f", backPos.x, backPos.z);
                speak("Туда сейчас нельзя: эта часть карты выгружена", true);
                return;
            }
            backPos.y = floorY + 0.5f;
            if (!teleportTo(backPos))
            {
                speak(canTeleport() ? "Телепорт не удался" : "Телепорт заработает после перезапуска игры", true);
                return;
            }
            haveBack = false;
            log("TELEPORT back to %.1f %.1f %.1f", backPos.x, backPos.y, backPos.z);
            speak("Вернул на прежнее место", true);
        }
    }

    std::string gameMode()
    {
        const uint32_t state = r32(addr::kGameState);
        // 3 is battles, and free walking in Helm's Deep too (test copy 09:34: state 3, walking flag 1, no message, the
        // stick walked the hero in the armoury; gameMode said "battle" and every walk was refused). HYPOTHESIS: the
        // flag reads 0 in real battles.
        // The Start menu (any tab, the Scenes viewer too) holds the iMain list array at 0x3b29a0 + 0x24 while open (test
        // copy 13:45: 0x54b3a0 open, 0 closed). Without this it read "battle" (state 3) or "other" (state 2), and Cross
        // there replayed the Scenes' movies again and again (Pelennor 13:40, likely the Minas Tirith "hangs" too).
        if (r32(0x3b29a0 + 0x24) != 0 && r32(kWalkingFlag) != 1)
            return "menu";
        // the siege of Helm's Deep fights in states 4 and 3 with the walking flag 0 (read "other", dev 2026-12-02)
        if (battleActive() && r32(kWalkingFlag) != 1)
            return "battle";
        if (state == 3)
            return r32(kWalkingFlag) == 1 && r32(kMessageKind) == 0 ? "explore" : "battle";
        // 5 is films and prompts, but also free walking inside the Elf Outpost (test copy 2026-11-28: state 5, walking
        // flag 1, no message, the stick walked the hero; the plain gameMode said "film" and the walker refused).
        // ...and a quest banner in state 5 is a message (Cross closes it; "Quest Completed: Follow Fellowship to
        // Moria" held 7 minutes while a film's Start was pressed).
        if (state == 5 && r32(kMessageKind) != 0)
            return "message";
        // the "Experience Earned" results screen reads state 5 with the walking flag 1: its menu object iExp
        // (0x3b0a74) holds its line array at +0x24 only while it shows (test copy 09:30: 0x583d40 and 6 lines on, 0 off)
        if (state == 5 && r32(0x3b0a74 + 0x24) != 0)
            return "message";
        if (state == 5 && r32(kWalkingFlag) != 1)
            return "film";
        if (state == 5)
            return "explore";
        // 4 is free walking in West Moria's caves too (screenshot 23:14, walking flag 1); while a level loads the
        // flag is 0
        if (state == 4)
            return r32(kMessageKind) != 0 ? "message" : r32(kWalkingFlag) == 1 ? "explore" : "other";
        // 7 is free roam too (zones with random battles: the forest past Trig_Zone056, 2026-11-28; the plain port walked
        // on there, the walking flag reads 1 while walking and 0 with the Start menu open, as in 6).
        if (state != 6 && state != 7)
            return "other";
        if (r32(kMessageKind) != 0)
            return "message";
        if (r32(kWalkingFlag) != 1)
            return "menu";
        return "explore";
    }

    namespace
    {
        // "Quest Completed / <quest>" banner: drawn, never in a message box, so it stayed silent (only its exp line
        // came through, player's test 2026-12-01; Speak with Gimli and Return to Gamling not at all, dev 2026-12-02).
        // Read from the journal's own state bytes instead: a quest going from started to completed is spoken.
        // A load or a new chapter changes many states at once: then nothing is said.
        std::map<std::string, int> questSeen;
        uint32_t questTab = 0;
        void questWatch()
        {
            const uint32_t tab = r32(0x3d48c8);
            const std::vector<QuestInfo> all = questTable();
            if (tab != questTab || all.empty())
            {
                questTab = tab;
                questSeen.clear();
                for (const QuestInfo &q : all)
                    questSeen[q.nameKey] = q.state;
                return;
            }
            std::vector<const QuestInfo *> done;
            int changes = 0;
            for (const QuestInfo &q : all)
            {
                const auto it = questSeen.find(q.nameKey);
                if (it == questSeen.end() || it->second == q.state)
                    continue;
                ++changes;
                if (it->second == 1 && q.state == 2)
                    done.push_back(&q);
            }
            if (changes > 0 && changes <= 4)
                for (const QuestInfo *q : done)
                    if (const std::string t = gameText(q->nameKey); !t.empty())
                    {
                        log("QUEST completed %s %s", q->code.c_str(), t.c_str());
                        speak("Задание выполнено: " + t, false);
                    }
            if (changes > 4)
                log("QUEST %d states changed at once (a load): not spoken", changes);
            for (const QuestInfo &q : all)
                questSeen[q.nameKey] = q.state;
        }
    }

    void navReset()
    {
        entries.clear();
        selected = 0;
        poolHead = 0;
        namesTable = 0;
        names.clear();
        textCache.clear();
        questTab = 0;
        navmapLevel("");
        walk = {};
        settle = {};
    }

    std::string gameTextOf(const std::string &key) { return gameText(key); }

    void navKey(const std::string &key)
    {
        if (key == "bug")
            return bugMark(); // before anything else: the mark must not stop or change the walk it describes
        if (key != "repeat")
            resumePending = false, retryPending = false;
        if (key == "walk" && !walk.on)
            walkRetries = 0;
        if (key == "story_fight")
            return storyFight();
        if (key == "goal")
        {
            // Delete: where to go now. The game's own current goal (the minimap's orange dot) is first in the quest
            // category; walk there at once.
            if (walk.on)
                walkEnd("Ходьба остановлена");
            if (heroActor() == 0 || gameMode() != "explore")
            {
                speak("Сейчас недоступно", true);
                return;
            }
            cat = kQuest;
            selected = 0;
            rebuild(heroPos());
            if (entries.empty() || !entries.front().objective)
            {
                std::string started;
                for (const QuestInfo &q : questTable())
                    if (q.state == 1)
                        if (const std::string t = gameText(q.nameKey); !t.empty())
                            started += (started.empty() ? "" : ", ") + t;
                speak(started.empty() ? "Игра сейчас не показывает цель на карте"
                                      : "Цели на карте нет. Начатые задания: " + started, true);
                return;
            }
            // the first goal not reached in the last 3 minutes; all of them reached lately: the nearest again.
            // A goal named for a started quest ("Метка задания: Speak with Legolas") before a plain one: Helm's Deep
            // flags its doors too (Blink_Bak1/2, Arm1, Wal2 with The, Ara, Leg at once) and Delete went from door to
            // door by the hall for ever (dev 2026-12-02).
            const Entry *pick = &entries.front();
            for (int pass = 0; pass < 2 && pick == &entries.front(); ++pass)
                for (const Entry &e : entries)
                {
                    if (!e.objective)
                        break;
                    if (pass == 0 && e.kind.find("Метка задания:") == std::string::npos)
                        continue;
                    const auto r = reachedGoals.find(e.id);
                    if (r == reachedGoals.end() || gameFrame() - r->second > 3u * 60u * 60u)
                    {
                        pick = &e;
                        break;
                    }
                }
            if (pick != &entries.front())
                log("GOAL skipping goals reached lately, to %s", pick->name.c_str());
            selected = pick->id;
            walkRetries = 0;
            walkStartTo(pick);
            return;
        }
        // Home / PageDown / PageUp and the categories only speak: the walk goes on (the player pressed Home five times
        // on one walk to hear the distance and stopped it each time, 2026-12-01)
        if (walk.on && (key == "tele" || key == "back"))
            walkEnd("Ходьба остановлена");
        if (key == "walk")
        {
            if (walk.on)
                walkEnd("Ходьба остановлена");
            else
                walkStart();
            return;
        }
        if (key == "tele")
            return teleport();
        if (key == "back")
            return teleportBack();
        if (heroActor() == 0)
        {
            speak("Сейчас недоступно", true);
            return;
        }
        const Vec3 hero = heroPos();
        if (key == "cat_next" || key == "cat_prev")
        {
            cat = (cat + (key == "cat_next" ? 1 : kCats - 1)) % kCats;
            selected = 0;
            rebuild(hero);
            speak(std::string(kCatNames[cat]) + ", " + std::to_string(entries.size()), true);
            return;
        }
        if (entries.empty() || gameFrame() - builtFrame > 180 || dist3(hero, builtPos) > 5.0f ||
            r32(addr::kEntityPool) != poolHead)
            rebuild(hero);
        long k = -1;
        for (size_t i = 0; i < entries.size(); ++i)
            if (entries[i].id == selected)
                k = static_cast<long>(i);
        if (key == "repeat")
            speakAt(k < 0 ? 0 : k, "repeat");
        else if (key == "next")
            speakAt(k < 0 ? 0 : k + 1, "next");
        else if (key == "prev")
            speakAt(k < 0 ? 0 : k - 1, "prev");
    }

    void navFrame()
    {
        static uint32_t tick = 0;
        if (tick % 30 == 0)
            questWatch();
        if (++tick % 60 == 0 && heroActor())
            loadNames(); // the level's names, its map of walked places with them
        if (gameMode() == "explore" && heroActor())
            navmapRecord(heroPos());
        else
            navmapJump();
        navmapTick();
        walkFrame();
        settleFrame();
        // A failed walk again after a second and a half of free walking (walkFailed).
        if (retryPending && !walk.on)
        {
            const uint32_t now = gameFrame();
            if (now - retryAsked > 2 * 60 * 60)
                retryPending = false;
            else if (gameMode() != "explore")
                retrySince = 0;
            else if (!retrySince)
                retrySince = now;
            else if (now - retrySince >= 90)
            {
                retryPending = false;
                log("WALK retry to %s", retryTarget.name.c_str());
                const Entry target = retryTarget;
                walkStartTo(&target);
            }
        }
        // Take a cut walk up again after a second of free walking (given up after five minutes).
        if (resumePending)
        {
            const uint32_t now = gameFrame();
            if (now - resumeAsked > 5 * 60 * 60)
                resumePending = false;
            else if (gameMode() != "explore")
                resumeSince = 0;
            else if (!resumeSince)
                resumeSince = now;
            else if (now - resumeSince >= 60)
            {
                log("WALK resume to %s", resumeTarget.name.c_str());
                const Entry target = resumeTarget;
                const auto dead = walk.deadEnds;
                const auto tried = walk.tried;
                const int vias = walk.vias;
                walkStartTo(&target);
                if (walk.on && walk.target.id == target.id)
                    walk.deadEnds = dead, walk.tried = tried, walk.vias = vias; // a battle does not reset what was tried
            }
        }
        if (headUntil)
        {
            float cam;
            if (gameFrame() >= headUntil || gameMode() != "explore")
                headUntil = 0, headLx = headLy = 0x80;
            else if (cameraHeading(cam))
            {
                const float r = wrap(headWant - cam) * kPi / 180.0f;
                headLx = static_cast<uint8_t>(std::clamp(128.0f - std::sin(r) * 127.0f, 0.0f, 255.0f));
                headLy = static_cast<uint8_t>(std::clamp(128.0f - std::cos(r) * 127.0f, 0.0f, 255.0f));
            }
        }
    }

    void navStop()
    {
        if (walk.on)
            walkEnd("Ходьба остановлена", false);
        headUntil = 0, headLx = headLy = 0x80;
    }

    void navHead(float degrees, uint32_t frames)
    {
        headWant = degrees;
        headUntil = gameFrame() + frames;
    }

    bool navTeleportTo(const Vec3 &p) { return teleportTo(p); }

    std::string navFrontier(size_t n)
    {
        std::string out;
        for (const Vec3 &p : navmapFrontier(heroPos(), n))
        {
            char b[80];
            std::snprintf(b, sizeof(b), "%.2f %.2f %.2f\n", p.x, p.y, p.z);
            out += b;
        }
        return out + "map " + std::to_string(navmapSize());
    }

    void navSave() { navmapSave(); }

    void navPad(const AccessPad &player, AccessPad *out)
    {
        const bool playerMoves = player.buttons != 0 || std::abs(int(player.lx) - 128) > 48 || std::abs(int(player.ly) - 128) > 48;
        if (walk.on && playerMoves)
        {
            walkEnd("Ходьба остановлена");
            return;
        }
        if (walk.on && walk.haveStick)
        {
            out->lx = walk.lx;
            out->ly = walk.ly;
        }
        else if (settle.on && settle.faceUntil)
        {
            out->lx = settle.lx;
            out->ly = settle.ly;
        }
        else if (headUntil)
        {
            out->lx = headLx;
            out->ly = headLy;
        }
    }

    std::string navDump()
    {
        loadNames();
        const Vec3 hero = heroPos();
        std::vector<std::pair<float, std::string>> rows;
        uint32_t n = r32(addr::kEntityPool), guard = 0;
        while (validPtr(n) && guard++ < 2000)
        {
            const uint32_t nid = r32(n + 0x84);
            if (nid)
            {
                const Vec3 p = v3(n + 0x40);
                const auto it = names.find(nid);
                char b[200];
                std::snprintf(b, sizeof(b), "%08x id=%04x type=%02x d=%7.1f pos %8.2f %7.2f %8.2f s=%u %s", n, nid,
                              r32(n + 0x88), dist3(p, hero), p.x, p.y, p.z, r32(n + 0x174),
                              it == names.end() ? "?" : it->second.c_str());
                rows.emplace_back(dist3(p, hero), b);
            }
            n = r32(n);
        }
        std::sort(rows.begin(), rows.end());
        char head[160];
        float cam = 0;
        const bool hasCam = cameraHeading(cam);
        std::snprintf(head, sizeof(head), "hero %.2f %.2f %.2f camera %s%.0f mode %s, %zu slots\n", hero.x, hero.y, hero.z,
                      hasCam ? "" : "(none) ", cam, gameMode().c_str(), rows.size());
        std::string out = head;
        for (const auto &r : rows)
            out += r.second + "\n";
        return out;
    }

    std::string navZoneTriggers()
    {
        std::string out;
        char line[160];
        for (const ZoneTrig &t : zoneTriggers())
        {
            float fy;
            const bool ground = collFloorUnder({t.pos.x, t.pos.y + 1.0f, t.pos.z}, 6.0f, fy);
            std::snprintf(line, sizeof line, "%-24s %8.1f %7.1f %8.1f%s\n", t.name.c_str(), t.pos.x, t.pos.y, t.pos.z,
                          ground ? " ground" : "");
            out += line;
        }
        return out;
    }

    // dev: autowalk to a trigger handle by name (tests of the level's own zones and fights)
    std::string navWalkTrigger(const std::string &want)
    {
        loadNames();
        const uint8_t *base = ram();
        // an object of the pool by name first (gamesave04, EregionChest_33, goal markers): Minas Tirith has a
        // marker and a trigger both named blinky_teleport2siege, 313 m apart, and the trigger won (12:38). The HUD
        // walks the pool by +0x70, which reaches objects the +0 chain does not (MidQuest_Blink2 in West Moria)
        for (const uint32_t link : {0x70u, 0x00u})
        {
        uint32_t n = r32(addr::kEntityPool), guard = 0;
        while (validPtr(n) && guard++ < 2000)
        {
            const auto it = names.find(r32(n + 0x84));
            if (it != names.end() && it->second == want)
            {
                Entry e;
                e.slot = n, e.id = r32(n + 0x84), e.checkAt = n + 0x84, e.posAt = n + 0x40, e.name = want;
                e.kind = "Объект " + want, e.cat = kAll, e.pos = v3(e.posAt);
                walkRetries = 0;
                walkStartTo(&e);
                return "walking to " + want;
            }
            n = r32(n + link);
        }
        }
        // or a trigger handle
        for (uint32_t a = 0x100000 + 0x24; a + 4 < 0x2000000; a += 4)
        {
            uint32_t v;
            std::memcpy(&v, base + a, 4);
            if (v != kHandleSig)
                continue;
            const uint32_t q = a - 0x24, nid = r32(q + 4), blob = r32(q + 0x1C);
            const auto it = names.find(nid);
            if (it == names.end() || it->second != want || !validPtr(blob))
                continue;
            Entry e;
            e.slot = q, e.id = nid, e.checkAt = q + 4, e.posAt = blob + 0x70, e.name = it->second;
            e.kind = "Триггер " + it->second, e.cat = kLink, e.pos = v3(e.posAt);
            walkRetries = 0;
            walkStartTo(&e);
            return "walking to " + want;
        }
        return "no trigger or object " + want;
    }
}
