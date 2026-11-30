// Shared bits of access.dll: the host the loader gave us, game memory reads, the log.
#pragma once

#include "../../port_mod/runtime/tta_access_api.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace acc
{
    extern const AccessHost *host;
    // The loader offers request_call / call_state (built after 2026-11-28 03:30).
    inline bool canRequestCall()
    {
        return host->size >= offsetof(AccessHost, call_state) + sizeof(void *) && host->request_call;
    }

    // The PCSX2 host writes into the emulator through write_mem (rdram is its mirror there).
    inline bool canWriteMem()
    {
        return host->size >= offsetof(AccessHost, write_mem) + sizeof(void *) && host->write_mem;
    }
    inline bool canTeleport() { return canRequestCall() || canWriteMem(); }
    inline bool canSaveState()
    {
        return host->size >= offsetof(AccessHost, save_state) + sizeof(void *) && host->save_state;
    }
    inline uint8_t *ram() { return host->rdram; }
    inline uint32_t r32(uint32_t a)
    {
        uint32_t v;
        std::memcpy(&v, ram() + (a & 0x1ffffffu), 4);
        return v;
    }
    inline uint16_t r16(uint32_t a)
    {
        uint16_t v;
        std::memcpy(&v, ram() + (a & 0x1ffffffu), 2);
        return v;
    }
    inline uint8_t r8(uint32_t a) { return ram()[a & 0x1ffffffu]; }
    inline float rf(uint32_t a)
    {
        float v;
        std::memcpy(&v, ram() + (a & 0x1ffffffu), 4);
        return v;
    }
    inline void w32(uint32_t a, uint32_t v) { std::memcpy(ram() + (a & 0x1ffffffu), &v, 4); }
    inline void wf(uint32_t a, float v) { std::memcpy(ram() + (a & 0x1ffffffu), &v, 4); }
    // Write into the game's memory: through the host when it offers write_mem (PCSX2: the mod reads a mirror),
    // straight into rdram otherwise (the port).
    inline void guestWrite(uint32_t a, const void *data, uint32_t n)
    {
        if (canWriteMem())
            host->write_mem(a & 0x1ffffffu, data, n);
        else
            std::memcpy(ram() + (a & 0x1ffffffu), data, n);
    }
    inline bool validPtr(uint32_t a) { return a >= 0x100000u && a < 0x2000000u; }
    // A zero-ended string in game memory (UTF-8 in this game), at most max bytes.
    std::string str(uint32_t a, size_t max = 512);

    uint32_t gameFrame(); // the game's frame counter 0x3b5720

    // The mod's log, access\access.log, one line each, also kept in memory for the dev server.
    void log(const char *format, ...);
    std::vector<std::string> recentLog(size_t n);

    std::wstring dir(); // access\ folder
    std::string utf8(const std::wstring &w);
}
