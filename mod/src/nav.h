// Navigation: the scanner (what is around, nearest first), autowalk (the analog stick steered every frame) and the
// game's own teleport. All on the game thread (nav.cpp).
#pragma once

#include "common.h"
#include "game.h"

#include <string>

namespace acc
{
    // Keys of the scanner and the walker: "next", "prev", "repeat", "cat_next", "cat_prev", "walk", "tele", "back".
    void navKey(const std::string &key);
    void navReset();
    void navFrame();                       // once a frame: the walker's steering
    void navPad(const AccessPad &player, AccessPad *out); // the player's own input (stops a walk) and the walker's stick
    std::string navDump();                 // every slot of the entity pool with its distance (dev server "scan")
    std::string gameMode();
    std::string gameTextOf(const std::string &key); // a localised text by its key ("" when not loaded)                // "explore", "message", "battle", "film", "menu", "other"
    void navSave();
    // Claude's explorer bot (dev server): hold a world heading, teleport, list the map's open ends.
    void navHead(float degrees, uint32_t frames);
    void navStop(); // dev "stop": ends a walk and a heading walk
    bool navTeleportTo(const Vec3 &p);
    std::string navFrontier(size_t n);                        // the map of walked places, before a hot reload
    std::string navZoneTriggers(); // dev: the level's Trig_Zone triggers, "ground" when on loaded floor
    std::string navWalkTrigger(const std::string &name); // dev: autowalk to a trigger handle by name
}
