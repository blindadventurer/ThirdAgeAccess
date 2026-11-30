// Routes over the game's own collision (collnav.cpp; NOTEBOOK: Havok world, Collision meshes in RAM).
#pragma once

#include "game.h"

#include <cstdint>
#include <string>
#include <vector>

namespace acc
{
    struct CollPlan
    {
        std::vector<Vec3> route;  // waypoints about every 2 m over mesh floors
        bool toGoal = false;      // the route ends at the goal; else at the loaded floor nearest to it
        float left = 0;           // metres from the route's end to the goal (0 when toGoal)
        bool leg = false;         // a leg of a long route: plan the next leg at its end
    };

    // Plans from start toward goal over the collision meshes now loaded. The game has ground only there (no height
    // field; off the meshes the hero floats in a void), and it loads the meshes of the next zones when the hero walks
    // through its zone triggers: a goal past the loaded ground gets a route to the edge nearest to it.
    // Empty route: no mesh floor under the start (`why` says so) or nothing nearer the goal.
    // `avoid`: dead ends already tried on this walk (edges where no new ground loaded): no edge within 12 m of one is
    // chosen again, and then the edge need not be nearer the goal than the start.
    CollPlan collPlan(const Vec3 &start, const Vec3 &goal, std::string &why, const std::vector<Vec3> &avoid = {});

    // Changes when the game loads or drops collision meshes (zones streaming). A 32 MB scan of words (~10 ms).
    uint64_t collMeshKey();

    // True when a mesh floor lies within `below` metres under p (or 0.7 m above it): the hero stands on real ground.
    bool collOnGround(const Vec3 &p, float below = 2.5f);

    // The loaded mesh floor at (p.x, p.z) nearest to p.y among those from 2 m over p down to `below` metres under it
    // (quest markers hang about 19 m over the ground); false when the place has no loaded ground.
    bool collFloorUnder(const Vec3 &p, float below, float &y);

    void collSetWallMode(int m); // dev tests: 0 walls as proven, 1 no walls, 2 the old wrong-axis test

    // Zone links (Trig_*Teleport*) carry the hero elsewhere when he steps in: routes keep 3 m off them (a heavy cost
    // per cell, not a wall) unless the goal itself is one of them.
    void collSetLinkZones(const std::vector<Vec3> &links);

    // The level's trigger boxes as the game places them (handle +0x1C placement blob: +0x20 full length along u and
    // full width along v, +0x40 u axis, +0x50 v axis, +0x70 centre; Rohan 2026-11-30). A teleport link's entry lies in
    // one of them: routes keep out of that whole box (not a square round the entry), unless the hero already stands
    // in it (a trigger fires on entering) or the goal is in it.
    struct TrigBox
    {
        Vec3 c;
        float ux, uz, vx, vz, hu, hv; // unit axes in x/z, half extents
        std::string name;
        bool contains(float x, float z, float grow) const
        {
            const float dx = x - c.x, dz = z - c.z;
            const float a = dx * ux + dz * uz, b = dx * vx + dz * vz;
            return (a < 0 ? -a : a) <= hu + grow && (b < 0 ? -b : b) <= hv + grow;
        }
    };
    void collSetTriggerBoxes(const std::vector<TrigBox> &boxes);
    void collSetBoxSkip(const std::string &name); // dev: one box name left out ("" none); "*" all boxes

    // Zone links seen carrying the hero (from where he stepped in to where he stood after): routes may use them as
    // one step, so a goal behind a link is planned through it.
    void collSetLinkPairs(const std::vector<std::pair<Vec3, Vec3>> &pairs);
    void collSetLinkAvoid(bool on); // dev tests

    // The level's whole collision (access\maps\<level>.coll from tools\levelmaps.py): plans also cross the blocks
    // the game has not streamed in yet. Set from navmapLevel; dev "fullmap 0|1".
    void collSetLevel(const std::string &key);
    void collSetFullMap(bool on);
    bool collFullMap(); // on and a file loaded

    // Per place: 1 can be walked to from start now, 0 not (ground known, no way), -1 unknown. `above`: how far over
    // the ground the place may hang (markers float metres up).
    std::vector<int8_t> collReach(const Vec3 &start, const std::vector<Vec3> &pts, const std::vector<float> &above);
    // A teleport seen carrying the hero: planned through from now on and appended to access\maps\<level>.links.
    void collLearnLink(const Vec3 &from, const Vec3 &to);
    // every walker tick: a teleport stood in for 4 s without carrying the hero is left out of routes for 10 min
    void collWatchLinks(const Vec3 &hero);
}
