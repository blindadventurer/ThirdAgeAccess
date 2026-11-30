// The mod's keys, polled once a frame on the game thread while the game window has the focus.
// PageDown / PageUp: next / previous object; Home: repeat; Ctrl+PageDown / Ctrl+PageUp: category;
// End: walk to the selected object (End again or any movement stops); Ctrl+End: teleport next to it;
// Ctrl+Home: back to where the hero stood before the teleport; Delete: walk to the game's current goal;
// Ctrl+Delete: bug mark (the walk's whole state into the log and, in PCSX2, a savestate into accessugs).
// None of them is bound by the port (README key list) or by NVDA (never Insert, CapsLock or the numpad).
#include "keys.h"
#include "common.h"
#include "nav.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace acc
{
    namespace
    {
        bool down[256] = {};

        // The game's window has the focus: in the port that is this process; with the PCSX2 host (tools\pcsx2_host)
        // it is the emulator's process, whose window the host gives as game_window.
        bool focused()
        {
            DWORD pid = 0, game = GetCurrentProcessId();
            GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            if (host && host->game_window)
                if (HWND w = static_cast<HWND>(host->game_window()))
                    GetWindowThreadProcessId(w, &game);
            return pid == game;
        }

        bool pressed(int vk)
        {
            const bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
            const bool edge = now && !down[vk];
            down[vk] = now;
            return edge;
        }
    }

    void keysFrame()
    {
        if (!focused())
        {
            for (bool &d : down)
                d = false;
            return;
        }
        const bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        const struct
        {
            int vk;
            const char *plain, *withCtrl;
        } keys[] = {{VK_NEXT, "next", "cat_next"}, {VK_PRIOR, "prev", "cat_prev"}, {VK_HOME, "repeat", "back"},
                    {VK_END, "walk", "tele"}, {VK_F9, "story_fight", "story_fight"}, // F9: free in the port
                    {VK_DELETE, "goal", "bug"}};                 // Delete: where to go now; Ctrl+Delete: bug mark
        for (const auto &k : keys)
            if (pressed(k.vk))
            {
                const char *what = ctrl ? k.withCtrl : k.plain;
                log("KEY %s", what);
                navKey(what);
            }
    }
}
