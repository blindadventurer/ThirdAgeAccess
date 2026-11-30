// The contract between the loader built into tta.exe (tta_access.cpp) and the hot-reloaded mod DLL (access.dll).
// C ABI only: the DLL is built separately and swapped while the game runs. Grow it at the end; bump the version when a
// field changes meaning.
#pragma once

#include <stdint.h>

#define ACCESS_API_VERSION 1

#ifdef __cplusplus
extern "C" {
#endif

// What the loader gives the mod. Every pointer stays valid until access_shutdown returns.
typedef struct AccessHost
{
    uint32_t size;      // sizeof(AccessHost) as the loader knows it
    uint32_t version;   // ACCESS_API_VERSION
    uint8_t *rdram;     // the game's 32 MB of PS2 memory; PS2 address a is rdram[a & 0x1ffffff]
    const wchar_t *dir; // the mod's folder, ending with a backslash (game\access\)
    uint32_t loads;     // 1 at the game's start, 2.. after each hot reload
    // A line in the loader's log (UTF-8).
    void (*log)(const char *line);
    // A game function by its PS2 address, called with up to 8 word arguments; the caller's registers are kept. Only
    // from the game thread inside access_frame. Returns 1 when the function returned normally (*result = v0).
    int (*call_game)(uint32_t address, const uint32_t *args, int count, uint32_t *result);
    // Ask the loader to reload the DLL at the next frame (even if the file did not change).
    void (*request_reload)(void);
    // The port's game window (an SDL window): its HWND, 0 when headless.
    void *(*game_window)(void);
    // --- added 2026-11-28 (check size before use) ---
    // The SAFE way to call a game function: queued, it runs as the game's own call from the main loop right after
    // this frame's tick (the loop's "jal 0x216118" is re-run after it returns, as tta_debug.cpp's StartEncounter).
    // Returns 0 when a call is already queued. call_game above runs it inside the hook and can leave the game broken
    // when guest code stops inside it (2026-11-28: a string lookup never returned and the main loop froze).
    int (*request_call)(uint32_t address, const uint32_t *args, int count);
    // 0 nothing queued, 1 queued, 2 running, 3 done (*result = v0); reading state 3 resets it to 0.
    int (*call_state)(uint32_t *result);
    // --- added 2026-11-29 (check size before use) ---
    // Write bytes into the game's memory where rdram is only a mirror (the PCSX2 host, tools\pcsx2_host); the port's
    // loader leaves it out (rdram there IS the game's memory). Returns 1 on success.
    int (*write_mem)(uint32_t address, const void *data, uint32_t count);
    // --- added 2026-11-30 (check size before use) ---
    // Save the emulator's whole state for a bug report into <dir>bugs\<name>.p2s (the PCSX2 host: PINE save into
    // its own slot 50, then copied; the player's slots are untouched). Runs in the background; 1 = started.
    int (*save_state)(const char *name);
} AccessHost;

// A controller read, as the game will see it (bozo::libs::PadInputState's fields).
typedef struct AccessPad
{
    uint16_t buttons; // bit set = pressed (Select 0, L3 1, R3 2, Start 3, Up 4, Right 5, Down 6, Left 7, L2 8, R2 9,
                      // L1 10, R1 11, Triangle 12, Circle 13, Cross 14, Square 15)
    uint8_t rx, ry, lx, ly; // sticks, 0x80 = centre, 0 = left / up, 0xff = right / down
} AccessPad;

// The DLL's exports (all called on the game thread).
typedef int (*access_init_fn)(const AccessHost *host);       // 1 = ready
typedef void (*access_shutdown_fn)(void);                      // stop every thread of the DLL before it is unloaded
typedef void (*access_frame_fn)(void);                         // once a game frame (the main loop's tick)
typedef void (*access_string_fn)(uint32_t key, uint32_t text, uint32_t caller); // after the game's string lookup
typedef void (*access_pad_fn)(int player, AccessPad *pad);     // after each controller read: the mod may change it

#ifdef __cplusplus
}
#endif
