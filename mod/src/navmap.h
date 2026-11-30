// The map of walked places (ported from the PCSX2 route's navmap.py): every place the hero walked is walkable, so the
// mod keeps them as a graph (nodes about a metre apart, edges between nodes walked one after the other) and plans
// autowalk routes over it. Per level, in access\maps\:
//   <level>.json         baked in advance (Claude's explorer bot, the PCSX2 route's chapter 1 walks), read only;
//   <level>.walked.json  what this player walked, written by the mod.
// Both are loaded into one graph. Coordinates are the game's metres (the same on the PAL and US discs).
#pragma once

#include "game.h"

#include <string>
#include <vector>

namespace acc
{
    void navmapLevel(const std::string &key); // switch level (loads its files); "" = none
    void navmapRecord(const Vec3 &p);         // the hero's position while he walks freely
    void navmapJump();                        // battle, film, load: no edge across what comes next
    void navmapSave();                        // writes the walked file when it changed
    void navmapTick();                        // saves every 30 s
    size_t navmapSize();
    // Waypoints over walked places from near `start` toward `goal`; empty when the known roads do not bring the hero
    // closer. The last waypoint is the known place nearest the goal (the walker goes straight from there).
    std::vector<Vec3> navmapRoute(const Vec3 &start, const Vec3 &goal);
    // The walked edges (known walkable lines) with an end inside a box, for the collision router.
    std::vector<std::pair<Vec3, Vec3>> navmapSegments(float x0, float z0, float x1, float z1);
    // Places the walker found blocked where the collision meshes show nothing (0.5 m cells, kept per level in the
    // walked file as "blocked": [[x, z], ...]).
    void navmapBlock(float x, float z);
    bool navmapBlocked(int cellX, int cellZ); // cell = floor(coordinate / 0.5)
    void navmapClearBlocks();                 // at each new walk
    // Unwalked edges of the map for the explorer: known places with few neighbours, nearest first.
    std::vector<Vec3> navmapFrontier(const Vec3 &from, size_t max);
}
