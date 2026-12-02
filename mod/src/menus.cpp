// Speaks the selected item of the game's menus and the pop-up messages, read from game memory each few frames.
// Ported from the PCSX2 route's companion\menus.py (PAL facts in NOTEBOOK.md). US build (SLUS-21027) addresses,
// checked 2026-11-28 on RAM dumps of the port: menu objects at PAL + 0xC00 (all 24 named by their update function at
// P+8), item class words at PAL + 0xAC0, menu base classes 0x381b98 (arrays at P+0x24, PAL 0x3810D8) and 0x381b70
// (arrays at P+0x8C, PAL 0x3810B0); message box pointer 0x3B3794, kind 0x3B3788, text marks PAL + 0xA50,
// DRAW_TEXT 0x4179D0 (UTF-16).
#include "menus.h"
#include "common.h"
#include "speech.h"

#include <cctype>
#include <cstdio>
#include <map>
#include <regex>
#include <string>
#include <unordered_map>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace acc
{
    namespace
    {
        constexpr uint32_t kRegion = 0x003AFC00, kRegionSize = 0x6000;
        constexpr uint32_t kBaseArrays24 = 0x381b98, kBaseArrays8C = 0x381b70;
        constexpr uint32_t kMessageShown = 0x3B3794, kMessageKind = 0x3B3788, kDrawText = 0x4179D0;
        constexpr uint32_t kMarks[2][2] = {{0x38DA18, 0x38DA28}, {0x38D9A8, 0x38D9B8}}; // questions, notices and tips
        constexpr uint32_t kNavm = 0x3B2A28;          // Start menu tab bar (iNavm)
        constexpr uint32_t kBattleTargets = 0x3A5AE4; // PAL 0x3A4EE4 + 0xC00: HYPOTHESIS, not checked on the port
        constexpr uint32_t kClassShift = 0xAC0;       // item class words, US = PAL + 0xAC0

        uint32_t us(uint32_t pal) { return pal + kClassShift; }

        std::string inl(uint32_t a, size_t n = 0x40)
        {
            std::string s = str(a, n);
            while (!s.empty() && s.back() == ' ')
                s.pop_back();
            size_t b = 0;
            while (b < s.size() && s[b] == ' ')
                ++b;
            return s.substr(b);
        }
        std::string sp(uint32_t ptrAt) { return inl(r32(ptrAt), 300); }
        int32_t i32(uint32_t a) { return static_cast<int32_t>(r32(a)); }

        struct Entry
        {
            std::string label, hint;
        };
        using Reader = Entry (*)(uint32_t e);

        Entry readLanguage(uint32_t e) { return {sp(e + 0x10), ""}; }
        Entry readTitle(uint32_t e) { return {sp(e + 4), ""}; }
        Entry readPopup(uint32_t e) { return {inl(e + 4), ""}; }
        Entry readSlot(uint32_t e)
        {
            const std::string place = sp(e + 0x0C);
            char b[400];
            if (place == "EMPTY")
                std::snprintf(b, sizeof(b), "%u, пусто", r32(e + 4));
            else
                std::snprintf(b, sizeof(b), "%u, %s, время %s", r32(e + 4), place.c_str(), inl(e + 0x19, 12).c_str());
            return {b, ""};
        }
        Entry readEquipSlot(uint32_t e)
        {
            std::string label = sp(e + 8), slot = sp(e + 0x0C);
            if (!slot.empty() && label.find(':') == std::string::npos)
                label = slot + ": " + label;
            return {label, sp(e + 0x10)};
        }
        Entry readItem(uint32_t e) { return {sp(e + 8), sp(e + 0x14)}; }
        Entry readSkillCat(uint32_t e)
        {
            const std::string cat = sp(e + 8), learning = sp(e + 4);
            return {learning.empty() ? cat : cat + ", изучается " + learning, ""};
        }
        Entry readSkill(uint32_t e)
        {
            static const std::map<std::string, std::string> states = {
                {"lLearned", "изучено"}, {"lLearning", "изучается"}, {"lLocked", "закрыто"}};
            const auto it = states.find(sp(e + 0x1C));
            std::string state = it == states.end() ? "" : it->second;
            const int32_t done = i32(e + 0x24), need = i32(e + 0x28);
            if (state == "изучается" && need > 0 && need < 1000)
                state += " " + std::to_string(done) + " из " + std::to_string(need);
            const std::string label = sp(e + 0x10);
            return {state.empty() ? label : label + ", " + state, sp(e + 0x14)};
        }
        Entry readChapter(uint32_t e) { return {sp(e + 4) + ", " + inl(e + 0x14, 8), sp(e + 0x10)}; }
        Entry readQuest(uint32_t e)
        {
            const std::string name = sp(e + 4), status = sp(e + 0x14), goal = sp(e + 0x10), text = sp(e + 0x0C);
            std::string hint = goal;
            if (!text.empty())
                hint += (hint.empty() ? "" : ". ") + text;
            return {status.empty() ? name : name + ", " + status, hint};
        }
        Entry readAction(uint32_t e)
        {
            std::string name = sp(e + 4);
            const int32_t cost = i32(e + 0x24);
            if (cost > 0 && cost < 1000)
                name += ", " + std::to_string(cost) + " очков действий";
            // +0x20 = 1: greyed, the game will not take it (Attack and the sword skills against the Watcher; PCSX2
            // 2026-11-29: Attack and Fluid Strike 1, Sword Craft, Company Might, Loudwater Fury 0)
            if (r32(e + 0x20) == 1)
                name += ", недоступно";
            return {name, sp(e + 0x0C)};
        }
        Entry readStatus(uint32_t e) { return {sp(e + 8), ""}; }
        Entry readOption(uint32_t e)
        {
            const std::string name = sp(e + 0x0C);
            const std::string value = r32(e + 4) ? sp(e + 0x14 + 4 * (r32(e + 8) & 1)) : sp(e + 0x20);
            return {value.empty() ? name : name + ": " + value, sp(e + 0x1C)};
        }
        Entry readCommand(uint32_t e) { return {sp(e + 4), ""}; }
        Entry readParty(uint32_t e)
        {
            return {sp(e + 4) + ", здоровье " + inl(e + 0x0C, 0x10) + ", очки действий " + inl(e + 0x1C, 0x10), ""};
        }
        // Treasure Acquired (iTreas, item class 0x381a78 US): 0x88-byte lines, the text inline at +0 ("Party:  Elfstone
        // of Nimble Crafting"), icon +0x80, item key +0x84 (dump research/port/res_1.bin, 2026-11-28; the screen
        // code 0x2071d0 steps the lines by 0x88).
        Entry readTreasure(uint32_t e)
        {
            std::string t = inl(e, 0x80), out;
            for (char c : t)
                if (!(c == ' ' && !out.empty() && out.back() == ' '))
                    out += c;
            if (out.rfind("Party:", 0) == 0)
                out = "Отряд:" + out.substr(6);
            return {out, ""};
        }
        Entry readAbility(uint32_t e) { return {sp(e + 4) + " " + std::to_string(r32(e + 0x10)), sp(e + 8)}; }

        struct Layout
        {
            uint32_t size; // 0: unknown, found by shape (quests)
            Reader read;
        };
        // PAL item class word -> layout (menus.py LAYOUTS); looked up as US = PAL + 0xAC0.
        const std::unordered_map<uint32_t, Layout> &layouts()
        {
            static const std::unordered_map<uint32_t, Layout> m = {
                {us(0x003804C8), {0x18, readLanguage}}, {us(0x00380558), {0x10, readTitle}},
                {us(0x00380720), {0x48, readPopup}},    {us(0x00380920), {0x28, readAction}},
                {us(0x00380C58), {0x20, readChapter}},  {us(0x00380CA0), {0, readQuest}},
                {us(0x00380DC0), {0x18, readSkillCat}}, {us(0x00380D78), {0x4C, readSkill}},
                {us(0x00380D30), {0x3C, readItem}},     {us(0x00380CE8), {0x20, readEquipSlot}},
                {us(0x0037E610), {0x80, readSlot}},     {us(0x00380968), {0x24, readStatus}},
                {us(0x00380BC8), {0x24, readOption}},   {us(0x00380E98), {0x44, readCommand}},
                {us(0x00380E50), {0x38, readParty}},    {us(0x00380E08), {0x18, readAbility}},
                {us(0x00380FB8), {0x88, readTreasure}},
            };
            return m;
        }
        const uint32_t kStatusClass = us(0x00380968);

        // Start menu tab -> the clip names of the screen it shows.
        const std::map<int, std::vector<std::string>> kTabScreens = {
            {0, {"iMain"}}, {1, {"iStat"}}, {2, {"iInv"}}, {3, {"iItems"}}, {4, {"iSkill"}}, {5, {"iQuest"}},
            {6, {"iStory"}}, {7, {"iOptions"}}};

        struct Seen
        {
            int32_t index;
            uint32_t array;
            std::string label;
            bool operator!=(const Seen &o) const { return index != o.index || array != o.array || label != o.label; }
        };
        std::map<uint32_t, Seen> last;
        int lastTab = -999;
        std::string lastMessage;
        uint32_t lastMessageBox = 0;
        bool spokenOnce = false;
        uint64_t lastTime = 0;
        uint32_t lastSource = 0;
        std::string lastText;
        uint32_t polls = 0;
        bool baseline = true; // the first poll after a (re)load: what is on screen is logged, not spoken

        bool messageQuestion = false; // the message just read is a question with answers
        std::string clip(uint32_t p) { return inl(r32(p + 4), 32); }
        std::string name(uint32_t p) { return clip(p) + "." + inl(r32(p + 8), 32); }

        void say(uint32_t source, const std::string &text, bool interrupt)
        {
            const uint64_t now = GetTickCount64();
            if (text == lastText && now - lastTime < 1000)
                return; // entering Options from the Start menu: the command, then the tab, both "Options"
            lastText = text;
            if (interrupt && source != lastSource && now - lastTime < 400)
                interrupt = false;
            speak(text, interrupt && spokenOnce);
            spokenOnce = true;
            lastTime = now;
            lastSource = source;
        }

        // The quest list's entry size is unknown: the index-th entry is found by its shape (a 4-digit code, a name
        // pointer, a style word 0x0038xxxx in the US build too).
        uint32_t nthQuest(uint32_t arr, int32_t index)
        {
            int n = 0;
            for (uint32_t o = 0; o + 12 < 0x1000; o += 4)
            {
                const uint32_t a = arr + o;
                bool digits = true;
                for (int i = 0; i < 4; ++i)
                    digits = digits && r8(a + i) >= 0x30 && r8(a + i) <= 0x39;
                const uint32_t namePtr = r32(a + 4), style = r32(a + 8);
                if (digits && validPtr(namePtr) && style >= 0x00380000u && style < 0x00390000u)
                {
                    if (n == index)
                        return a;
                    ++n;
                }
            }
            return 0;
        }

        std::string fromUtf16(uint32_t a, size_t maxChars)
        {
            std::wstring w;
            for (size_t i = 0; i < maxChars; ++i)
            {
                const uint16_t c = r16(a + static_cast<uint32_t>(i * 2));
                if (!c)
                    break;
                w += static_cast<wchar_t>(c);
            }
            return utf8(w);
        }

        std::string tidy(std::string t)
        {
            for (auto &c : t)
                if (c == '_')
                    c = ' ';
            size_t at;
            // a button icon in the tips: "Press ||||t to review details about your party members" (Triangle opens
            // the Start menu, dev 2026-12-03); another icon letter is not known yet: said as "button"
            while ((at = t.find("||||")) != std::string::npos)
            {
                const char b = at + 4 < t.size() ? t[at + 4] : 0;
                t.replace(at, b ? 5 : 4, b == 't' ? "Triangle" : "button");
            }
            while ((at = t.find("\\n")) != std::string::npos)
                t.replace(at, 2, " ");
            while ((at = t.find("  ")) != std::string::npos)
                t.erase(at, 1);
            return t;
        }

        // The pop-up on screen, or "" when none / unchanged.
        std::string message()
        {
            const uint32_t kind = r32(kMessageKind);
            uint32_t box = 0;
            std::string text;
            messageQuestion = false;
            if (kind == 3)
            {
                box = kDrawText;
                text = fromUtf16(kDrawText, 0x200);
            }
            else
            {
                box = r32(kMessageShown);
                if (!validPtr(box) || (kind != 1 && kind != 2))
                {
                    lastMessage.clear();
                    lastMessageBox = 0;
                    return "";
                }
                for (const auto &mark : kMarks)
                    for (uint32_t o = 0; o + 8 < 0x200; o += 4)
                        if (r32(box + o) == mark[0] && r32(box + o + 4) == mark[1])
                        {
                            // the question mark: a box with answers (Epic Scene, Gamling's "Deeping Wall", save
                            // questions; dev 2026-12-03: plain talks and notices carry 0x38D960 / 0x38D9A8)
                            messageQuestion = &mark == &kMarks[0];
                            text = inl(box + o + 8, 0x180);
                            goto found;
                        }
            found:;
            }
            text = tidy(text);
            // DRAW_TEXT also holds numbers and labels between tips ("0" was spoken once): a message has 3+ letters.
            int letters = 0;
            for (unsigned char c : text)
                letters += std::isalpha(c) || c >= 0x80;
            // The same tip shows first through DRAW_TEXT, then in its box: one line per text until no message is up.
            if (letters < 3 || text == lastMessage)
                return "";
            // A box that still points to an earlier tip for one poll (the Chests tip came back 7 s later, just
            // before the loot notice replaced it, run7; the Action Points tip again 40 s later): the same text within 5 minutes is not news.
            static std::map<std::string, uint64_t> recent;
            const uint64_t now = GetTickCount64();
            const auto seen = recent.find(text);
            // ...but a question asked again is the player talking again (Gamling's "Deeping Wall" after "No" was
            // silent, dev 2026-12-03): a question always speaks.
            if (seen != recent.end() && now - seen->second < 300000 && !messageQuestion)
            {
                log("MESSAGE again (kind %u box %08x, not spoken) %s", kind, box, text.c_str());
                lastMessage = text;
                return "";
            }
            recent[text] = now;
            log("MESSAGE kind %u box %08x", kind, box);
            lastMessageBox = box;
            lastMessage = text;
            return text;
        }

        bool rawKey(const std::string &s)
        {
            static const std::regex key("[a-z0-9]+(_[a-z0-9]+)+");
            return std::regex_match(s, key);
        }

        struct Change
        {
            uint32_t p;
            int32_t index;
            uint32_t array, itemClass;
            Entry e;
        };
    }

    void menusReset()
    {
        baseline = true;
        last.clear();
        lastTab = -999;
        lastMessage.clear();
        lastMessageBox = 0;
    }

    void menusPoll()
    {
        if (++polls % 3 != 0) // every third game frame: 20 polls a second
            return;
        const std::string msg = message();
        std::vector<Change> changed;
        // A new Start menu tab: its screen speaks again even if unchanged.
        const int32_t tab = i32(kNavm + 0x18);
        if (tab != lastTab && r32(kNavm - 0x0C) == 1)
        {
            if (lastTab != -999)
            {
                const auto it = kTabScreens.find(tab);
                for (auto l = last.begin(); l != last.end();)
                {
                    bool drop = false;
                    if (it != kTabScreens.end())
                        for (const auto &c : it->second)
                            drop = drop || clip(l->first) == c;
                    l = drop ? last.erase(l) : std::next(l);
                }
            }
            lastTab = tab;
        }
        for (uint32_t p = kRegion; p < kRegion + kRegionSize - 0xC0; p += 4)
        {
            const uint32_t base = r32(p);
            if (base != kBaseArrays24 && base != kBaseArrays8C)
                continue;
            const uint32_t arrOff = base == kBaseArrays24 ? 0x24 : 0x8C, itemOff = base == kBaseArrays24 ? 0x30 : 0x98;
            const int32_t index = i32(p + 0x18);
            if (i32(p + 0x14) == -1 || (r32(p - 0x0C) != 1 && clip(p) != "iItems"))
            {
                last.erase(p);
                continue;
            }
            const uint32_t arr = r32(p + arrOff), count = r32(p + arrOff + 4), itemClass = r32(p + itemOff);
            if (!(index >= 0 && static_cast<uint32_t>(index) < count && count <= 64) || !arr)
                continue;
            Entry e;
            const auto lay = layouts().find(itemClass);
            if (lay != layouts().end())
            {
                uint32_t at = lay->second.size ? arr + static_cast<uint32_t>(index) * lay->second.size : nthQuest(arr, index);
                if (at)
                    e = lay->second.read(at);
                if (itemClass == us(0x00380FB8))
                {
                    // Treasure Acquired has no cursor: every line at once ("Трофеи: Elegost: ..., Отряд: ...")
                    std::string all;
                    for (uint32_t k = 0; k < count; ++k)
                        all += (k ? ". " : "") + readTreasure(arr + k * 0x88).label;
                    e.label = "Трофеи: " + all;
                }
            }
            const Seen key{index, arr, e.label};
            const auto it = last.find(p);
            if (it == last.end() || it->second != key)
            {
                last[p] = key;
                changed.push_back({p, index, arr, itemClass, e});
            }
        }
        if (baseline)
        {
            // A hot reload in the middle of a screen spoke "No" (the Epic Scene question's menu kept from earlier):
            // the screen as found is not news.
            baseline = false;
            for (const auto &c : changed)
                log("MENU baseline P=%08x %s index=%d label=%s", c.p, name(c.p).c_str(), c.index, c.e.label.c_str());
            if (!msg.empty())
                log("MESSAGE baseline %s", msg.c_str());
            return;
        }
        if (!msg.empty())
        {
            log("MESSAGE %s", msg.c_str());
            say(1, msg, true);
            // A question's answers come from the pop-up menu, which keeps its last entry between questions: Gamling's
            // "Let me lead you to the Deeping Wall" opened on "Yes" as the question before had left it, and "Yes" was
            // not spoken (dev 2026-12-03). With a new message, the cursor's answer is said again.
            for (const auto &[p, seen] : last)
            {
                if (!messageQuestion || clip(p) != "iPopup" || seen.label.empty())
                    continue;
                bool inChanged = false;
                for (const auto &c : changed)
                    inChanged = inChanged || c.p == p;
                if (!inChanged)
                {
                    log("MENU popup again P=%08x label=%s", p, seen.label.c_str());
                    speak(seen.label, false);
                }
            }
        }
        // Several at once: the first interrupts, the others queue. Three or more is the Start menu being built: only
        // the tab and its screen's menus speak.
        const bool rebuilt = changed.size() >= 3;
        int newTab = -1;
        for (const auto &c : changed)
            if (clip(c.p) == "iNavm")
                newTab = c.index;
        std::vector<std::string> shown;
        if (const auto it = kTabScreens.find(newTab); it != kTabScreens.end())
            shown = it->second;
        for (size_t n = 0; n < changed.size(); ++n)
        {
            const Change &c = changed[n];
            const std::string cl = clip(c.p);
            bool quiet;
            if (newTab < 0)
                quiet = rebuilt && n > 0;
            else
            {
                bool inShown = false;
                for (const auto &s : shown)
                    inShown = inShown || s == cl;
                quiet = rebuilt && cl != "iNavm" && !inShown;
            }
            log("MENU%s P=%08x %s index=%d array=%08x class=%08x label=%s hint=%s", quiet ? " quiet" : "", c.p,
                name(c.p).c_str(), c.index, c.array, c.itemClass, c.e.label.c_str(), c.e.hint.c_str());
            if (quiet || c.e.label.empty())
                continue;
            if (c.itemClass == kStatusClass && r32(kBattleTargets) > 0)
                continue;
            say(c.p, c.e.label, n == 0 && msg.empty() && c.itemClass != kStatusClass);
            if (!c.e.hint.empty() && !rawKey(c.e.hint))
                speak(c.e.hint, false);
        }
    }
}
