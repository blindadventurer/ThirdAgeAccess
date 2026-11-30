// Path finding over the game's collision meshes (NOTEBOOK: Havok world, Collision meshes in RAM). Havok mesh subparts
// in RAM: {vertex base, 12 (x, y, z floats), vertex count, index base, 1, 6 (three u16 indices), triangle count}.
// Proven 2026-11-28 (Frida census of the hkWorld): these meshes are ALL the ground there is. No height field exists;
// off the meshes the hero keeps his height and walks in a void. The level streams meshes in as the hero walks through
// its Trig_Zone triggers (Lua SendMsg 900 {zones}: past Trig_Zone056 the outpost's 2947 triangles appeared).
// So: a cell with no mesh floor is NOT walkable, and a goal past the loaded ground gets a route to the loaded floor
// nearest to it; the walker plans again when new meshes load.
// The world's y points UP (live 2026-11-28: the camera's look-at point, the hero's head, is 1.3 m over his feet in y;
// the port notes' "y down" is the render space). The body spans y + 0.3 .. y + 1.7 over the feet at y.
// Grid of 0.5 m; a cell keeps every mesh floor height (normal within 53 degrees of vertical; a cell counts when its
// centre lies within 0.3 m of the triangle, so thin strips and seams leave no holes) and the height ranges of the
// steep triangles crossing it (walls, only where they stand). Moves between neighbour cells keep
// to floors within 0.7 m; a wall blocks when it spans the body.
#include "collnav.h"
#include "navmap.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <cstring>
#include <queue>
#include <string>
#include <unordered_map>

namespace acc
{
    namespace
    {
        // kStep: 0.5 m a 0.5 m cell = 45 degrees: the hero walked no steeper than 36 degrees in 99.5 % of 12379 walked
        // steps over five levels, 47 degrees in 99.9 % (jumps, drops); 54 degrees let routes climb the Warg cave's walls
        constexpr float kCell = 0.5f, kStep = 0.5f, kBodyLo = 0.65f, kBodyHi = 1.7f, kMargin = 0.3f; // kBodyLo: a stair riser (0.4 m) is no wall

        struct Tri
        {
            float p[3][3];
            bool file = false; // from the level file, not streamed into RAM yet
        };

        struct Subpart
        {
            uint32_t at, vb, nv, ib, nt;
        };

        // Every subpart descriptor in RAM (a 32 MB scan of words, about 10 ms).
        std::vector<Subpart> findSubparts()
        {
            std::vector<Subpart> out;
            const uint8_t *base = ram();
            for (uint32_t a = 0x100000; a + 28 < 0x2000000; a += 4)
            {
                uint32_t w[7];
                std::memcpy(w, base + a, 28);
                // w[4]: index type 1 (16-bit) in the low byte; other bytes can be set (the altar ruins' mesh:
                // 0x01067001, missed while the whole word had to be 1)
                if (w[1] != 12 || (w[4] & 0xff) != 1 || w[5] != 6)
                    continue;
                const uint32_t vb = w[0], nv = w[2], ib = w[3], nt = w[6];
                if (!validPtr(vb) || !validPtr(ib) || nv < 3 || nv > 65536 || nt < 1 || nt > 200000)
                    continue;
                if ((vb & 0x1ffffffu) + nv * 12 > 0x2000000u || (ib & 0x1ffffffu) + nt * 6 > 0x2000000u)
                    continue;
                // copies of a descriptor (the same buffers) come and go in RAM: Snowbourne's 6380-triangle mesh was
                // listed once, twice or three times from second to second, the mesh key changed each time and the
                // walker planned again and again to other edges (test copy 08:10). One entry per mesh.
                bool dup = false;
                for (const Subpart &o : out)
                    dup = dup || (o.vb == vb && o.ib == ib && o.nt == nt);
                if (dup)
                    continue;
                out.push_back({a, vb, nv, ib, nt});
            }
            return out;
        }

        std::vector<Tri> loadTriangles()
        {
            std::vector<Tri> out;
            for (const Subpart &s : findSubparts())
            {
                const size_t before = out.size();
                bool ok = true;
                for (uint32_t t = 0; t < s.nt && ok; ++t)
                {
                    Tri tri;
                    for (int k = 0; k < 3; ++k)
                    {
                        const uint16_t v = r16(s.ib + t * 6 + k * 2);
                        if (v >= s.nv)
                        {
                            ok = false;
                            break;
                        }
                        for (int c = 0; c < 3; ++c)
                            tri.p[k][c] = rf(s.vb + v * 12 + c * 4);
                        ok = ok && std::isfinite(tri.p[k][0]) && std::isfinite(tri.p[k][1]) && std::isfinite(tri.p[k][2]);
                    }
                    if (ok)
                        out.push_back(tri);
                }
                if (!ok)
                    out.resize(before);
            }
            return out;
        }

        bool isFloor(const Tri &t)
        {
            const float ux = t.p[1][0] - t.p[0][0], uy = t.p[1][1] - t.p[0][1], uz = t.p[1][2] - t.p[0][2];
            const float vx = t.p[2][0] - t.p[0][0], vy = t.p[2][1] - t.p[0][1], vz = t.p[2][2] - t.p[0][2];
            const float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
            const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
            return len > 1e-9f && std::fabs(ny) / len >= 0.3f; // stairs are steep ramps (ny 0.35-0.6, the altar ruins); the 0.7 m step per 0.5 m cell keeps cliffs out
        }

        // Height of the floor triangle's plane at (px, pz) when the point lies within kMargin of the triangle (xz).
        bool floorAt(const Tri &t, float px, float pz, float &y)
        {
            const float ax = t.p[0][0], ay = t.p[0][1], az = t.p[0][2], bx = t.p[1][0], by = t.p[1][1], bz = t.p[1][2],
                        cx = t.p[2][0], cy = t.p[2][1], cz = t.p[2][2];
            const float area = (bx - ax) * (cz - az) - (bz - az) * (cx - ax);
            if (std::fabs(area) < 1e-6f)
                return false;
            const float sgn = area > 0 ? 1.0f : -1.0f;
            const float ex[3][4] = {{ax, az, bx, bz}, {bx, bz, cx, cz}, {cx, cz, ax, az}};
            for (const auto &e : ex)
            {
                const float dx = e[2] - e[0], dz = e[3] - e[1], l = std::hypot(dx, dz);
                if (l < 1e-6f)
                    return false;
                if (sgn * (dx * (pz - e[1]) - dz * (px - e[0])) / l < -kMargin)
                    return false;
            }
            const float den = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz);
            const float l1 = ((bz - cz) * (px - cx) + (cx - bx) * (pz - cz)) / den;
            const float l2 = ((cz - az) * (px - cx) + (ax - cx) * (pz - cz)) / den;
            y = l1 * ay + l2 * by + (1 - l1 - l2) * cy;
            return true;
        }

        struct Grid
        {
            float x0 = 0, z0 = 0;
            int w = 0, h = 0;
            std::unordered_map<int, std::vector<float>> floors;
            std::unordered_map<int, std::vector<std::pair<float, float>>> walls;
            std::vector<uint8_t> loaded; // the cell has a floor the game has streamed in (RAM), not only the file's
            const std::vector<float> &floorsAt(int c) const
            {
                static const std::vector<float> none;
                const auto it = floors.find(c);
                return it == floors.end() ? none : it->second;
            }
            std::vector<uint8_t> learned; // the walker was blocked here
            int at(int j, int i) const { return j * w + i; }
            bool in(int j, int i) const { return j >= 0 && i >= 0 && j < h && i < w; }
        };

        bool g_ignoreLearned = false; // plan once more without the bump-learned walls (see collPlan)
        bool g_noSquares = false;     // plan once more with the exact trigger boxes only (see collPlan)
        void build(Grid &g, const std::vector<Tri> &tris)
        {
            const float x1 = g.x0 + g.w * kCell, z1 = g.z0 + g.h * kCell;
            g.learned.assign(static_cast<size_t>(g.w) * g.h, 0);
            g.loaded.assign(static_cast<size_t>(g.w) * g.h, 0);
            for (int j = 0; j < g.h; ++j)
                for (int i = 0; i < g.w; ++i)
                    if (!g_ignoreLearned &&
                        navmapBlocked(static_cast<int>(std::floor(g.x0 / kCell)) + i, static_cast<int>(std::floor(g.z0 / kCell)) + j))
                        g.learned[static_cast<size_t>(g.at(j, i))] = 1;
            for (const Tri &t : tris)
            {
                float mnx = 1e9f, mxx = -1e9f, mnz = 1e9f, mxz = -1e9f, mny = 1e9f, mxy = -1e9f;
                for (const auto &p : t.p)
                    mnx = std::min(mnx, p[0]), mxx = std::max(mxx, p[0]), mny = std::min(mny, p[1]),
                    mxy = std::max(mxy, p[1]), mnz = std::min(mnz, p[2]), mxz = std::max(mxz, p[2]);
                if (mxx < g.x0 || mnx > x1 || mxz < g.z0 || mnz > z1)
                    continue;
                if (isFloor(t))
                {
                    const int i0 = std::max(0, static_cast<int>((mnx - kMargin - g.x0) / kCell)),
                              i1 = std::min(g.w - 1, static_cast<int>((mxx + kMargin - g.x0) / kCell));
                    const int j0 = std::max(0, static_cast<int>((mnz - kMargin - g.z0) / kCell)),
                              j1 = std::min(g.h - 1, static_cast<int>((mxz + kMargin - g.z0) / kCell));
                    for (int j = j0; j <= j1; ++j)
                        for (int i = i0; i <= i1; ++i)
                        {
                            float y;
                            if (!floorAt(t, g.x0 + (i + 0.5f) * kCell, g.z0 + (j + 0.5f) * kCell, y))
                                continue;
                            if (!t.file)
                                g.loaded[static_cast<size_t>(g.at(j, i))] = 1;
                            auto &list = g.floors[g.at(j, i)];
                            bool dup = false;
                            for (float f : list)
                                dup = dup || std::fabs(f - y) < 0.15f;
                            if (!dup)
                                list.push_back(y);
                        }
                }
                else
                {
                    // A steep triangle: sample it every 0.15 m and give a cell the triangle's height range from the
                    // samples within 0.2 m of its centre only. The whole triangle's range made a long embankment a
                    // wall along its full length (outpost walk, 18:31); any sample in the cell shut the 1 m wide
                    // switchback stairs of the altar ruins (20:55, tools\gridprobe.py --wallr).
                    float len = 0;
                    for (int e = 0; e < 3; ++e)
                        len = std::max(len, std::sqrt((t.p[(e + 1) % 3][0] - t.p[e][0]) * (t.p[(e + 1) % 3][0] - t.p[e][0]) +
                                                      (t.p[(e + 1) % 3][1] - t.p[e][1]) * (t.p[(e + 1) % 3][1] - t.p[e][1]) +
                                                      (t.p[(e + 1) % 3][2] - t.p[e][2]) * (t.p[(e + 1) % 3][2] - t.p[e][2])));
                    const int n = std::clamp(static_cast<int>(len / 0.15f) + 1, 1, 600);
                    std::unordered_map<int, std::pair<float, float>> local;
                    for (int ka = 0; ka <= n; ++ka)
                        for (int kb = 0; kb <= n - ka; ++kb)
                        {
                            const float fa = static_cast<float>(ka) / n, fb = static_cast<float>(kb) / n;
                            float q[3];
                            for (int c = 0; c < 3; ++c)
                                q[c] = t.p[0][c] + fa * (t.p[1][c] - t.p[0][c]) + fb * (t.p[2][c] - t.p[0][c]);
                            const int i = static_cast<int>(std::floor((q[0] - g.x0) / kCell)),
                                      j = static_cast<int>(std::floor((q[2] - g.z0) / kCell));
                            for (int dj = -1; dj <= 1; ++dj)
                                for (int di = -1; di <= 1; ++di)
                                    if (g.in(j + dj, i + di))
                                    {
                                        const float cx = g.x0 + (i + di + 0.5f) * kCell - q[0],
                                                    cz = g.z0 + (j + dj + 0.5f) * kCell - q[2];
                                        if (cx * cx + cz * cz > 0.2f * 0.2f)
                                            continue;
                                        auto [it, fresh] = local.try_emplace(g.at(j + dj, i + di), q[1], q[1]);
                                        if (!fresh)
                                            it->second.first = std::min(it->second.first, q[1]),
                                            it->second.second = std::max(it->second.second, q[1]);
                                    }
                        }
                    for (const auto &[c, span] : local)
                        g.walls[c].push_back(span);
                }
            }
        }

        // y points up: the body spans y + kBodyLo (just over the feet) .. y + kBodyHi (head).
        // Test switch (dev command "walls up|off|down"): off ignores walls, down is the old wrong-axis body test.
        int g_wallMode = 0;
        int wallMode() { return g_wallMode; }

        bool blocked(const Grid &g, int c, float y)
        {
            if (wallMode() == 1)
                return false;
            const auto it = g.walls.find(c);
            if (it == g.walls.end())
                return false;
            for (const auto &[lo, hi] : it->second)
                if (wallMode() == 2 ? (lo < y - kBodyLo && hi > y - kBodyHi) : (lo < y + kBodyHi && hi > y + kBodyLo))
                    return true;
            return false;
        }

        // The floor the walker stands on when it enters cell c from height y; false when there is none within a step
        // (void, a cliff up or down) or a wall stands there.
        bool enter(const Grid &g, int c, float y, float &out, bool ignoreWalls = false)
        {
            if (g.learned[static_cast<size_t>(c)])
                return false;
            // the HIGHEST floor within a step: a ramp laid over a flat floor is walked on top (the nearest one kept
            // the planner under the ramp out of the troll's cave by Hadhod, 22:20)
            float best = -1e9f;
            bool any = false;
            for (float f : g.floorsAt(c))
                if (std::fabs(f - y) <= kStep && f > best)
                    best = f, any = true;
            if (!any)
                return false;
            out = best;
            return ignoreWalls || !blocked(g, c, out);
        }

        // The whole level's collision from its level pack (tools\levelmaps.py -> access\maps\<level>.coll; NOTEBOOK
        // "LEVEL PACKS GIVE THE WHOLE LEVEL": each block equals a Havok subpart the game streams into RAM, vertex for
        // vertex). RAM holds only the zones loaded now; the file adds the rest, so a route can lead to the part of
        // the loaded ground that really goes on (the Mausoleum: the walker tried the ring's dead end, the way on was
        // the lower floor). Blocks already in RAM are skipped (same counts and first vertex).
        struct FileBlock
        {
            uint32_t nv = 0, nt = 0;
            float v0[3] = {0, 0, 0};
            float mnx = 0, mxx = 0, mnz = 0, mxz = 0;
            std::vector<Tri> tris;
        };
        std::string g_levelKey;
        std::vector<FileBlock> g_file;
        bool g_fullMap = true;
        constexpr float kFileRadius = 120.0f; // file triangles planned over round the start (grid size)

        std::vector<std::pair<Vec3, Vec3>> g_filePairs;
        // teleports that did not carry the hero although he stood in them (closed until a story step: Rohan's
        // Trigger_To_SEvillage1, 02:26): left out of routes for 10 minutes
        std::vector<std::pair<Vec3, uint32_t>> g_deadLinks;
        bool linkDead(const Vec3 &from)
        {
            for (const auto &[p, f] : g_deadLinks)
                if (gameFrame() - f < 36000 && std::hypot(p.x - from.x, p.z - from.z) < 2.0f)
                    return true;
            return false;
        }

        // The game's own minimaps as walkable masks (tools\minimask.py -> access\maps\<level>.mini; 2026-11-30):
        // each area's Apt picture of light (walkable) and dark fills placed on its world rectangle, 0.5 m cells,
        // kept only where the bot's walked trails lie on the light fill (Rohan 91-100 %). What a sighted player sees.
        struct MiniMap
        {
            float x0 = 0, z0 = 0, x1 = 0, z1 = 0;
            uint32_t cols = 0, rows = 0;
            std::vector<uint8_t> cells;
        };
        std::vector<MiniMap> g_mini;

        void loadMiniMaps(const std::wstring &path)
        {
            g_mini.clear();
            FILE *f = _wfopen(path.c_str(), L"rb");
            if (!f)
                return;
            char head[12];
            uint32_t n = 0;
            if (std::fread(head, 1, 12, f) == 12 && std::memcmp(head, "TMIN", 4) == 0)
                std::memcpy(&n, head + 8, 4);
            for (uint32_t k = 0; k < n && k < 64; ++k)
            {
                MiniMap m;
                float b[4];
                uint32_t cr[2];
                if (std::fread(b, 4, 4, f) != 4 || std::fread(cr, 4, 2, f) != 2 || cr[0] > 20000 || cr[1] > 20000)
                    break;
                m.x0 = b[0], m.z0 = b[1], m.x1 = b[2], m.z1 = b[3], m.cols = cr[0], m.rows = cr[1];
                m.cells.resize(static_cast<size_t>(m.cols) * m.rows);
                if (std::fread(m.cells.data(), 1, m.cells.size(), f) != m.cells.size())
                    break;
                g_mini.push_back(std::move(m));
            }
            std::fclose(f);
            log("COLL %zu minimaps of the level", g_mini.size());
        }

        // -1 no minimap covers the place, 1 a minimap draws it walkable, 0 the minimaps there draw it dark
        int miniState(float x, float z)
        {
            int st = -1;
            for (const MiniMap &m : g_mini)
            {
                if (x < m.x0 || x >= m.x1 || z < m.z0 || z >= m.z1)
                    continue;
                const uint32_t i = static_cast<uint32_t>((x - m.x0) / 0.5f), j = static_cast<uint32_t>((z - m.z0) / 0.5f);
                if (i >= m.cols || j >= m.rows)
                    continue;
                if (m.cells[static_cast<size_t>(j) * m.cols + i])
                    return 1;
                st = 0;
            }
            return st;
        }

        void loadLevelLinks(const std::wstring &path, bool clear = true)
        {
            if (clear)
                g_filePairs.clear();
            FILE *f = _wfopen(path.c_str(), L"rb");
            if (!f)
                return;
            char line[512];
            while (std::fgets(line, sizeof line, f))
            {
                char name[128], dest[128];
                Vec3 a, b;
                if (std::sscanf(line, "%127[^\t]\t%f\t%f\t%f\t%127[^\t]\t%f\t%f\t%f", name, &a.x, &a.y, &a.z, dest, &b.x,
                                &b.y, &b.z) != 8)
                    continue;
                const std::string n = name;
                if (n.rfind("Shortcut", 0) == 0 || n.find("Test") != std::string::npos ||
                    n.find("heat") != std::string::npos || n.find("HEAT") != std::string::npos)
                    continue; // debug shortcuts
                if ((a.x == 0 && a.y == 0 && a.z == 0) || (b.x == 0 && b.y == 0 && b.z == 0))
                    continue; // an unplaced trigger (Rohan's Trigger_Hive_Riders2 at 0, 0, 0)
                g_filePairs.push_back({a, b});
            }
            std::fclose(f);
            log("COLL %zu teleport links from the level file", g_filePairs.size());
        }

        void loadLevelFile(const std::string &key)
        {
            g_file.clear();
            std::string safe;
            for (char c : key)
                safe += (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') ? c : '_';
            const std::wstring file = dir() + L"maps\\" + std::wstring(safe.begin(), safe.end()) + L".coll";
            FILE *f = _wfopen(file.c_str(), L"rb");
            if (!f)
            {
                log("COLL no full map for %s", key.c_str());
                return;
            }
            std::vector<uint8_t> b;
            uint8_t buf[65536];
            size_t n;
            while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
                b.insert(b.end(), buf, buf + n);
            std::fclose(f);
            uint32_t head[3];
            if (b.size() < 12 || std::memcmp(b.data(), "TCOL", 4) != 0)
                return;
            std::memcpy(head, b.data(), 12);
            size_t o = 12, tris = 0;
            for (uint32_t k = 0; k < head[2] && o + 8 <= b.size(); ++k)
            {
                FileBlock blk;
                std::memcpy(&blk.nv, &b[o], 4);
                std::memcpy(&blk.nt, &b[o + 4], 4);
                o += 8;
                const size_t vbytes = blk.nv * 12, ibytes = blk.nt * 6, pad = ibytes % 4 ? 2 : 0;
                if (o + vbytes + ibytes > b.size())
                    break;
                std::vector<float> v(blk.nv * 3);
                std::memcpy(v.data(), &b[o], vbytes);
                std::vector<uint16_t> ix(blk.nt * 3);
                std::memcpy(ix.data(), &b[o + vbytes], ibytes);
                std::memcpy(blk.v0, v.data(), 12);
                blk.mnx = blk.mnz = 1e30f, blk.mxx = blk.mxz = -1e30f;
                for (uint32_t t = 0; t < blk.nt; ++t)
                {
                    Tri tri;
                    bool ok = true;
                    for (int c = 0; c < 3 && ok; ++c)
                    {
                        const uint16_t vi = ix[t * 3 + c];
                        ok = vi < blk.nv;
                        if (ok)
                            for (int d = 0; d < 3; ++d)
                                tri.p[c][d] = v[vi * 3 + d];
                    }
                    if (!ok)
                        continue;
                    for (const auto &q : tri.p)
                        blk.mnx = std::min(blk.mnx, q[0]), blk.mxx = std::max(blk.mxx, q[0]),
                        blk.mnz = std::min(blk.mnz, q[2]), blk.mxz = std::max(blk.mxz, q[2]);
                    blk.tris.push_back(tri);
                }
                tris += blk.tris.size();
                o += vbytes + ibytes + pad;
                g_file.push_back(std::move(blk));
            }
            log("COLL full map %s: %zu blocks, %zu triangles", key.c_str(), g_file.size(), tris);
            loadLevelLinks(file.substr(0, file.size() - 5) + L".links");
            loadMiniMaps(file.substr(0, file.size() - 5) + L".mini");
            loadLevelLinks(file.substr(0, file.size() - 5) + L".learned", false); // doors learned in play
        }

        // The triangles worth planning over: near the start in height (not the battle arena 580 m below) and within
        // 500 m across; with `full`, also the level file's blocks not in RAM, within 200 m.
        std::vector<Tri> nearTriangles(const Vec3 &start, bool full = false)
        {
            std::vector<Tri> out;
            for (const Tri &t : loadTriangles())
            {
                bool near = false;
                for (const auto &p : t.p)
                    near = near || (std::fabs(p[1] - start.y) < 150.0f && std::hypot(p[0] - start.x, p[2] - start.z) < 500.0f);
                if (near)
                    out.push_back(t);
            }
            if (!full || !g_fullMap || g_file.empty())
                return out;
            std::vector<std::array<float, 5>> inRam; // nv, nt, first vertex
            for (const Subpart &sp : findSubparts())
                inRam.push_back({static_cast<float>(sp.nv), static_cast<float>(sp.nt), rf(sp.vb), rf(sp.vb + 4), rf(sp.vb + 8)});
            for (const FileBlock &blk : g_file)
            {
                if (blk.mnx > start.x + kFileRadius || blk.mxx < start.x - kFileRadius || blk.mnz > start.z + kFileRadius ||
                    blk.mxz < start.z - kFileRadius)
                    continue;
                bool loaded = false;
                for (const auto &r : inRam)
                    loaded = loaded || (r[0] == static_cast<float>(blk.nv) && r[1] == static_cast<float>(blk.nt) &&
                                        r[2] == blk.v0[0] && r[3] == blk.v0[1] && r[4] == blk.v0[2]);
                if (loaded)
                    continue;
                for (const Tri &t : blk.tris)
                {
                    bool near = false;
                    for (const auto &p : t.p)
                        near = near || (std::fabs(p[1] - start.y) < 150.0f && std::fabs(p[0] - start.x) < kFileRadius &&
                                         std::fabs(p[2] - start.z) < kFileRadius);
                    if (near)
                    {
                        out.push_back(t);
                        out.back().file = true;
                    }
                }
            }
            return out;
        }
    }

    void collSetLevel(const std::string &key)
    {
        if (key == g_levelKey)
            return;
        g_levelKey = key;
        if (key.empty())
            g_file.clear();
        else
            loadLevelFile(key);
    }
    void collSetFullMap(bool on) { g_fullMap = on; }
    bool collFullMap() { return g_fullMap && !g_file.empty(); }

    void collSetWallMode(int m) { g_wallMode = m; }

    namespace
    {
        std::vector<Vec3> g_links;
    }
    namespace
    {
        bool g_linkAvoid = true;
    }
    void collSetLinkAvoid(bool on) { g_linkAvoid = on; }
    void collSetLinkZones(const std::vector<Vec3> &links) { g_links = links; }
    namespace
    {
        std::vector<std::pair<Vec3, Vec3>> g_pairs;
    }
    void collSetLinkPairs(const std::vector<std::pair<Vec3, Vec3>> &pairs) { g_pairs = pairs; }
    namespace
    {
        std::vector<TrigBox> g_boxes;
        // the smallest trigger box holding a link's entry (the hero stood just inside it when he was carried off)
        const TrigBox *boxOfEntry(const Vec3 &entry)
        {
            const TrigBox *best = nullptr;
            for (const TrigBox &b : g_boxes)
                if (std::fabs(entry.y - b.c.y) < 6.0f && b.contains(entry.x, entry.z, 0.6f) &&
                    (!best || b.hu * b.hv < best->hu * best->hv))
                    best = &b;
            return best;
        }
    }
    void collSetTriggerBoxes(const std::vector<TrigBox> &boxes) { g_boxes = boxes; }
    namespace
    {
        std::string g_boxSkip;
    }
    void collSetBoxSkip(const std::string &name) { g_boxSkip = name; }

    uint64_t collMeshKey()
    {
        // sorted, and without the 2-triangle stubs: those move about in RAM and changed the key every few seconds
        // with the same 2305 triangles loaded (Osgiliath, test copy 11:32: the walker replanned and paced)
        std::vector<std::array<uint32_t, 3>> keys;
        for (const Subpart &s : findSubparts()) // not the descriptor's own address: its copies move
            if (s.nt > 2)
                keys.push_back({s.vb, s.ib, s.nt});
        std::sort(keys.begin(), keys.end());
        uint64_t k = 1469598103934665603ull;
        for (const auto &e : keys)
            for (uint32_t v : e)
                k = (k ^ v) * 1099511628211ull;
        return k;
    }

    bool collOnGround(const Vec3 &p, float below)
    {
        for (const Tri &t : nearTriangles(p))
        {
            float y;
            if (isFloor(t) && floorAt(t, p.x, p.z, y) && y <= p.y + kStep && y >= p.y - below)
                return true;
        }
        return false;
    }

    bool collFloorUnder(const Vec3 &p, float below, float &y)
    {
        bool any = false;
        for (const Tri &t : nearTriangles(p))
        {
            float f;
            if (isFloor(t) && floorAt(t, p.x, p.z, f) && f <= p.y + 2.0f && f >= p.y - below &&
                (!any || std::fabs(f - p.y) < std::fabs(y - p.y)))
                y = f, any = true;
        }
        return any;
    }

    CollPlan collPlanFine(const Vec3 &start, const Vec3 &goal, std::string &why, const std::vector<Vec3> &avoid)
    {
        const auto t0 = std::chrono::steady_clock::now();
        CollPlan plan;
        const std::vector<Tri> tris = nearTriangles(start, true);
        if (tris.empty())
        {
            why = "no collision meshes near";
            return plan;
        }
        // The grid covers the loaded meshes (they are all the ground there is), the start and the goal's side of them.
        float mnx = start.x, mxx = start.x, mnz = start.z, mxz = start.z;
        for (const Tri &t : tris)
            for (const auto &p : t.p)
                mnx = std::min(mnx, p[0]), mxx = std::max(mxx, p[0]), mnz = std::min(mnz, p[2]), mxz = std::max(mxz, p[2]);
        const float win = (g_fullMap && !g_file.empty()) ? 140.0f : 400.0f;
        mnx = std::max(mnx, start.x - win), mxx = std::min(mxx, start.x + win);
        mnz = std::max(mnz, start.z - win), mxz = std::min(mxz, start.z + win);
        Grid g;
        g.x0 = std::floor((mnx - 2.0f) / kCell) * kCell; // on the world's 0.5 m cells (learned blocks use them)
        g.z0 = std::floor((mnz - 2.0f) / kCell) * kCell;
        g.w = static_cast<int>((mxx - g.x0 + 2.0f) / kCell) + 1;
        g.h = static_cast<int>((mxz - g.z0 + 2.0f) / kCell) + 1;
        build(g, tris);
        auto cellOf = [&](float x, float z)
        { return std::make_pair(static_cast<int>(std::floor((z - g.z0) / kCell)), static_cast<int>(std::floor((x - g.x0) / kCell))); };
        const auto [sj, si] = cellOf(start.x, start.z);
        const int s = g.at(sj, si);
        // The floor under the hero: the nearest within a metre and a half (he stands on it, or just over it).
        float sy = 1e9f;
        for (float f : g.floorsAt(s))
            if (std::fabs(f - start.y) <= 1.5f && std::fabs(f - start.y) < std::fabs(sy - start.y))
                sy = f;
        if (sy > 1e8f)
        {
            why = "no floor under the hero (" + std::to_string(tris.size()) + " triangles)";
            return plan;
        }
        const float gx = goal.x, gz = goal.z;
        auto hdist = [&](int c)
        { return std::hypot(g.x0 + (c % g.w + 0.5f) * kCell - gx, g.z0 + (c / g.w + 0.5f) * kCell - gz); };
        std::vector<Vec3> links; // the zone links to keep off: all but one at the goal or at the start
        for (const Vec3 &l : g_links)
            if (g_linkAvoid && std::hypot(l.x - goal.x, l.z - goal.z) > 3.0f && std::hypot(l.x - start.x, l.z - start.z) > 3.0f)
                links.push_back(l);
        // the level's teleport triggers too (also those not named Teleport: Rohan's RohanB1_CamTrig1..4 threw the
        // hero between (-254, 226) and (112, 92) again and again, 23:53, their arrival points sit by the other
        // end's trigger); 6 m round them, unless the goal is there. Used on purpose only as a link step.
        // A trigger fires when the hero ENTERS it (the game's overlap test 0x157578 compares this frame's overlaps
        // with the last one's), so standing in one after arriving is safe, but stepping out and back in fires it.
        // The arrival points sit by the other end's trigger (Rohan's PIW_Bridge 1.5 m from Trigger_SEvillage, whose
        // box reaches 7 m from its centre: the bridge walk turned back into it and the hero was thrown to the village
        // every 4 s, 03:15). Keeping off the links round the start sent the walk the wrong way: the arrival has
        // Cam_To_SEvillage2 1.5 m west and Trigger_SEvillage 1.5 m east, so the only free way was north-east, into
        // the teleport; with them left alone the route to the bridge is 81 m straight west (dev "plan", 03:40). So
        // the links within 6 m of the start (the hero stands in or by them: walking away does not fire them) are not
        // kept off; the others get 6 m round them.
        std::vector<Vec3> fileLinks;
        // links whose trigger box is known: that box, exactly (grown by the hero's 0.5 m), instead of a square. Kept
        // off unless the hero stands in it now or the goal is in it (Rohan: the arrival PIW_Bridge is 3 cm outside
        // Trigger_Bridge_Morwain, 16.7 m x 2.5 m; the old 6 m square was left out near the start and the first
        // step east or south walked into the box and back to the village, 03:15-03:45).
        std::vector<const TrigBox *> boxes;
        auto keepBox = [&](const Vec3 &entry)
        {
            const TrigBox *b = g_linkAvoid ? boxOfEntry(entry) : nullptr;
            if (!b)
                return false;
            if (g_boxSkip == "*" || b->name == g_boxSkip)
                return true;
            if (!b->contains(start.x, start.z, 0.0f) && !b->contains(goal.x, goal.z, 0.5f) &&
                std::find(boxes.begin(), boxes.end(), b) == boxes.end())
                boxes.push_back(b);
            return true;
        };
        for (const auto &pr : g_filePairs)
            if (!keepBox(pr.first) && g_linkAvoid && std::hypot(pr.first.x - goal.x, pr.first.z - goal.z) > 6.0f &&
                std::hypot(pr.first.x - start.x, pr.first.z - start.z) > 6.0f)
                fileLinks.push_back(pr.first);
        for (const auto &pr : g_pairs)
            keepBox(pr.first);
        for (const Vec3 &l : g_links)
            keepBox(l);
        // The search runs over (cell, floor) states, not cells (2026-11-30): one height per cell let the cheapest path's
        // floor win, so Gamling's room 6 m under Helm's Deep's hall (floors 25.3 / 31.05 at one x, z) and Rohan's
        // bridge deck over the bank could not be reached. A state is a cell and the index of one of its floors
        // (at most kMaxFloors); state ids count only the floors that exist (base[c] .. base[c + 1]).
        constexpr size_t kMaxFloors = 8;
        const size_t n = static_cast<size_t>(g.w) * g.h;
        std::vector<int> base(n + 1, 0);
        for (size_t c = 0; c < n; ++c)
            base[c + 1] = base[c] + static_cast<int>(std::min(g.floorsAt(static_cast<int>(c)).size(), kMaxFloors));
        const size_t states = static_cast<size_t>(base[n]);
        std::vector<int> cellOfState(states);
        for (size_t c = 0; c < n; ++c)
            for (int k = base[c]; k < base[c + 1]; ++k)
                cellOfState[static_cast<size_t>(k)] = static_cast<int>(c);
        auto heightOf = [&](int st)
        {
            const int cc = cellOfState[static_cast<size_t>(st)];
            return g.floorsAt(cc)[static_cast<size_t>(st - base[static_cast<size_t>(cc)])];
        };
        auto stateAt = [&](int cc, float y) // the state of cell cc's floor nearest y, -1 when the cell has none
        {
            int best = -1;
            float bd = 1e30f;
            for (int k = base[static_cast<size_t>(cc)]; k < base[static_cast<size_t>(cc) + 1]; ++k)
                if (std::fabs(heightOf(k) - y) < bd)
                    bd = std::fabs(heightOf(k) - y), best = k;
            return best;
        };
        const int s0 = stateAt(s, sy);
        if (s0 < 0)
        {
            why = "no floor state under the hero";
            return plan;
        }
        std::vector<float> dist(states, 1e30f);
        std::vector<int> came(states, -1);
        using Item = std::pair<float, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
        dist[static_cast<size_t>(s0)] = 0;
        open.push({hdist(s) / kCell, s0});
        int found = -1, nearest = -1;
        float nearestD = 1e30f;
        // An edge: a floor cell next to a cell with no floor at all (the void past the loaded ground), away from
        // the dead ends already tried.
        auto edgeOk = [&](int cc)
        {
            const int cj = cc / g.w, ci = cc % g.w;
            bool edge = false;
            for (int dj = -3; dj <= 3 && !edge; ++dj) // within 1.5 m: a cliff wall often lines the loaded edge
                for (int di = -3; di <= 3 && !edge; ++di)
                    edge = !g.in(cj + dj, ci + di) || g.floors.count(g.at(cj + dj, ci + di)) == 0;
            if (!edge)
                return false;
            const float cx = g.x0 + (ci + 0.5f) * kCell, cz = g.z0 + (cj + 0.5f) * kCell;
            for (const Vec3 &d : avoid)
                if (std::hypot(cx - d.x, cz - d.z) < 12.0f)
                    return false;
            return std::hypot(cx - start.x, cz - start.z) > 10.0f || avoid.empty();
        };
        size_t visited = 0;
        int farLink = -1; // a link's entry (state) whose far end is off the grid, nearest the goal
        float farLinkD = 1e30f;
        int otherFloor = -1; // a state by the goal on another floor
        std::vector<const TrigBox *> boxStep;
        auto relax = [&](int v, float nc, int from)
        {
            if (nc < dist[static_cast<size_t>(v)])
            {
                dist[static_cast<size_t>(v)] = nc;
                came[static_cast<size_t>(v)] = from;
                open.push({nc + hdist(cellOfState[static_cast<size_t>(v)]) / kCell, v});
            }
        };
        while (!open.empty())
        {
            const auto [prio, us] = open.top();
            open.pop();
            const float c = dist[static_cast<size_t>(us)];
            const int u = cellOfState[static_cast<size_t>(us)];
            const float hu = heightOf(us);
            if (prio > c + hdist(u) / kCell + 1e-3f)
                continue; // stale entry
            ++visited;
            const float du = hdist(u);
            if (du < nearestD - 1e-3f && edgeOk(u))
                nearestD = du, nearest = us;
            if (du <= 1.5f) // objects stand against walls; markers hang over the ground
            {
                // ...on the goal's own floor: Gamling's marker in Helm's Deep is in the room under the hall, and the
                // hall's floor 6 m over it counted as arrived (test copy 11:05). Another floor only as a last resort.
                if (std::fabs(hu - goal.y) < 4.0f)
                {
                    found = us;
                    break;
                }
                if (otherFloor < 0)
                    otherFloor = us;
            }
            const int uj = u / g.w, ui = u % g.w;
            for (int dj = -1; dj <= 1; ++dj)
                for (int di = -1; di <= 1; ++di)
                {
                    if (!dj && !di)
                        continue;
                    const int j = uj + dj, i = ui + di;
                    if (!g.in(j, i))
                        continue;
                    const int v = g.at(j, i);
                    if (g.learned[static_cast<size_t>(v)])
                        continue;
                    // The hero stands where he is: the widened walls of a fence he leans on must not shut him in, so
                    // the first 1.5 m round him take floors only (a real wall there is learned when he bumps it).
                    const bool nearStart = std::abs(j - sj) <= 3 && std::abs(i - si) <= 3;
                    if (dj && di) // no corner cutting past a wall or a gap
                    {
                        float f1, f2;
                        if (!enter(g, g.at(uj, i), hu, f1, nearStart) || !enter(g, g.at(j, ui), hu, f2, nearStart))
                            continue;
                    }
                    float step = (dj && di) ? 1.4142f : 1.0f;
                    // ground the game has not streamed in: the way on, but the hero cannot step there until its zone
                    // loads (a ledge stop, Mausoleum 20:10), so loaded ground is preferred three to one
                    if (!g.loaded[static_cast<size_t>(v)])
                        step += (dj && di) ? 2.8284f : 2.0f;
                    if (!g_mini.empty() &&
                        miniState(g.x0 + (i + 0.5f) * kCell, g.z0 + (j + 0.5f) * kCell) == 0)
                        step += (dj && di) ? 2.8284f : 2.0f; // dark on the game's minimap: rock, wall or drop
                    if (!boxes.empty())
                    {
                        const float vx = g.x0 + (i + 0.5f) * kCell, vz = g.z0 + (j + 0.5f) * kCell;
                        for (const TrigBox *b : boxes)
                            if (b->contains(vx, vz, 0.5f))
                                boxStep.push_back(b);
                    }
                    if (!g_noSquares && (!links.empty() || !fileLinks.empty()))
                    {
                        const float vx = g.x0 + (i + 0.5f) * kCell, vz = g.z0 + (j + 0.5f) * kCell;
                        for (const Vec3 &l : fileLinks)
                            if (std::fabs(vx - l.x) < 6.0f && std::fabs(vz - l.z) < 6.0f)
                                step += 200.0f;
                        for (const Vec3 &l : links)
                            if (std::fabs(vx - l.x) < 3.0f && std::fabs(vz - l.z) < 3.0f)
                                step += 200.0f; // East Moria 04:19: walks ping-ponged through the drummer's link
                    }
                    // every floor of the next cell within a step of this one is a way on (a ramp over a flat floor,
                    // a deck over a bank: each is a state of its own now)
                    for (int vs = base[static_cast<size_t>(v)]; vs < base[static_cast<size_t>(v) + 1]; ++vs)
                    {
                        const float f = heightOf(vs);
                        if (std::fabs(f - hu) > kStep || (!nearStart && blocked(g, v, f)))
                            continue;
                        float cost = step;
                        for (const TrigBox *b : boxStep) // a trigger box on this floor only (not the floor over it)
                            if (f > b->c.y - 3.0f && f < b->c.y + 1.5f)
                                cost += 200.0f;
                        relax(vs, c + cost, us);
                    }
                    boxStep.clear();
                }
            // a known zone link: standing where it was stepped into carries the hero to its far end
            for (int list = 0; list < 2; ++list)
                for (const auto &[from, to] : list ? g_filePairs : g_pairs)
                {
                    const float ux = g.x0 + (ui + 0.5f) * kCell, uz = g.z0 + (uj + 0.5f) * kCell;
                    // from the trigger's own level: its centre is over the floor it stands on, never under it (Helm's
                    // Deep's armory door at y 27.7 was "entered" from the terrace at 30.2 over it, 23:08)
                    if (std::hypot(ux - from.x, uz - from.z) > 1.0f || hu > from.y + 1.0f || hu < from.y - 3.0f || linkDead(from))
                        continue;
                    const auto [tj, ti] = cellOf(to.x, to.z);
                    if (!g.in(tj, ti))
                    {
                        // the far end lies past the planning window (Rohan's village camera link to (-254, 226), 400 m):
                        // the link itself is a way toward the goal when its far end is nearer the goal
                        const float dto = std::hypot(to.x - gx, to.z - gz);
                        if (dto < farLinkD)
                            farLinkD = dto, farLink = us;
                        continue;
                    }
                    const int vs = stateAt(g.at(tj, ti), to.y);
                    if (vs < 0 || std::fabs(heightOf(vs) - to.y) > 3.0f)
                        continue;
                    relax(vs, c + 4.0f, us);
                }
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        const std::string stats = std::to_string(tris.size()) + " triangles, grid " + std::to_string(g.w) + "x" +
                                  std::to_string(g.h) + ", " + std::to_string(visited) + " states, " +
                                  std::to_string(static_cast<int>(ms)) + " ms";
        int end = found;
        // the goal's floor not loaded: an edge of the loaded ground first (zones load the floor), the floor over or
        // under it only when no edge is left
        if (end < 0 && otherFloor >= 0 && nearest < 0)
            end = found = otherFloor;
        const bool floorHunt = end < 0 && otherFloor >= 0; // any edge will do: the xz distance cannot show the gain
        if (end < 0 && farLink >= 0 && farLinkD + 20.0f < std::min(nearestD, hdist(s)))
        {
            end = farLink; // into the link: it carries the hero most of the way
            plan.left = farLinkD;
        }
        if (end < 0)
        {
            // The goal is past the loaded ground (or cut off): go to the reachable floor nearest to it, if that gains.
            if (nearest < 0 || (avoid.empty() && nearestD > hdist(s) - 3.0f && !floorHunt))
            {
                why = "nothing nearer the goal over the loaded floors (" + stats + ")";
                return plan;
            }
            end = nearest;
            plan.left = nearestD;
        }
        plan.toGoal = found >= 0;
        std::vector<int> cells; // states along the route
        for (int k = end; k >= 0; k = came[static_cast<size_t>(k)])
            cells.push_back(k);
        std::reverse(cells.begin(), cells.end());
        auto pointOf = [&](int st)
        {
            const int cc = cellOfState[static_cast<size_t>(st)];
            return Vec3{g.x0 + (cc % g.w + 0.5f) * kCell, heightOf(st), g.z0 + (cc / g.w + 0.5f) * kCell};
        };
        for (size_t k = 4; k < cells.size(); k += 4) // a waypoint every 2 m
            plan.route.push_back(pointOf(cells[k]));
        if (!plan.toGoal && cells.size() % 4 != 0) // the edge itself is the point to reach
            plan.route.push_back(pointOf(cells.back()));
        why = std::string(plan.toGoal ? "to the goal, " : "to the loaded edge, ") + std::to_string(cells.size() / 2) +
              " m" + (plan.toGoal ? "" : ", then " + std::to_string(static_cast<int>(plan.left)) + " m left") + " (" +
              stats + ")";
        if (!boxes.empty())
        {
            why += ", keeps out of";
            for (const TrigBox *b : boxes)
                why += " " + b->name;
        }
        return plan;
    }
    // Which places can be walked to from here now: one flood (not a route per place) over the loaded meshes, the
    // level file's ground within 200 m and the known teleport links, with the planner's step and wall rules.
    // 1 reached, 0 not reached, -1 unknown (outside the window or no ground known there). For the scanner's
    // "Пока недоступно" (the player 2026-11-29: show only what can be walked to now, as the game shows a sighted
    // player only the way it lets him go).
    std::vector<int8_t> collReach(const Vec3 &start, const std::vector<Vec3> &pts, const std::vector<float> &above)
    {
        std::vector<int8_t> out(pts.size(), -1);
        const std::vector<Tri> tris = nearTriangles(start, true);
        if (tris.empty())
            return out;
        const float win = 200.0f;
        float mnx = start.x - win, mxx = start.x + win, mnz = start.z - win, mxz = start.z + win;
        Grid g;
        g.x0 = std::floor((mnx - 2.0f) / kCell) * kCell;
        g.z0 = std::floor((mnz - 2.0f) / kCell) * kCell;
        g.w = static_cast<int>((mxx - g.x0 + 2.0f) / kCell) + 1;
        g.h = static_cast<int>((mxz - g.z0 + 2.0f) / kCell) + 1;
        build(g, tris);
        auto cellOf = [&](float x, float z)
        { return std::make_pair(static_cast<int>(std::floor((z - g.z0) / kCell)), static_cast<int>(std::floor((x - g.x0) / kCell))); };
        const auto [sj, si] = cellOf(start.x, start.z);
        if (!g.in(sj, si))
            return out;
        float sy = 1e9f;
        for (float f : g.floorsAt(g.at(sj, si)))
            if (std::fabs(f - start.y) <= 1.5f && std::fabs(f - start.y) < std::fabs(sy - start.y))
                sy = f;
        if (sy > 1e8f)
            return out;
        // over (cell, floor) states as collPlanFine (2026-11-30): with one height per cell the floor under another
        // (Helm's Deep's stable, the armory room under the terrace) read as not reachable and the scanner hid it
        const size_t n = static_cast<size_t>(g.w) * g.h;
        std::vector<int> base(n + 1, 0);
        for (size_t c = 0; c < n; ++c)
            base[c + 1] = base[c] + static_cast<int>(std::min<size_t>(g.floorsAt(static_cast<int>(c)).size(), 8));
        auto heightOf = [&](int c, int k) { return g.floorsAt(c)[static_cast<size_t>(k - base[static_cast<size_t>(c)])]; };
        std::vector<uint8_t> reached(static_cast<size_t>(base[n]), 0);
        std::vector<std::pair<int, int>> queue; // (cell, state)
        queue.reserve(65536);
        {
            const int c0 = g.at(sj, si);
            int best = -1;
            for (int k = base[static_cast<size_t>(c0)]; k < base[static_cast<size_t>(c0) + 1]; ++k)
                if (best < 0 || std::fabs(heightOf(c0, k) - sy) < std::fabs(heightOf(c0, best) - sy))
                    best = k;
            if (best < 0)
                return out;
            reached[static_cast<size_t>(best)] = 1;
            queue.push_back({c0, best});
        }
        for (size_t qi = 0; qi < queue.size(); ++qi)
        {
            const auto [u, us] = queue[qi];
            const int uj = u / g.w, ui = u % g.w;
            const float hu = heightOf(u, us);
            for (int dj = -1; dj <= 1; ++dj)
                for (int di = -1; di <= 1; ++di)
                {
                    if (!dj && !di)
                        continue;
                    const int j = uj + dj, i = ui + di;
                    if (!g.in(j, i))
                        continue;
                    const int v = g.at(j, i);
                    if (g.learned[static_cast<size_t>(v)])
                        continue;
                    const bool nearStart = std::abs(j - sj) <= 3 && std::abs(i - si) <= 3;
                    for (int vs = base[static_cast<size_t>(v)]; vs < base[static_cast<size_t>(v) + 1]; ++vs)
                    {
                        const float f = heightOf(v, vs);
                        if (reached[static_cast<size_t>(vs)] || std::fabs(f - hu) > kStep || (!nearStart && blocked(g, v, f)))
                            continue;
                        reached[static_cast<size_t>(vs)] = 1;
                        queue.push_back({v, vs});
                    }
                }
            const float ux = g.x0 + (ui + 0.5f) * kCell, uz = g.z0 + (uj + 0.5f) * kCell;
            for (int list = 0; list < 2; ++list)
                for (const auto &[from, to] : list ? g_filePairs : g_pairs)
                {
                    if (std::hypot(ux - from.x, uz - from.z) > 1.0f || hu > from.y + 1.0f || hu < from.y - 3.0f)
                        continue;
                    const auto [tj, ti] = cellOf(to.x, to.z);
                    if (!g.in(tj, ti))
                        continue;
                    const int v = g.at(tj, ti);
                    int best = -1;
                    for (int k = base[static_cast<size_t>(v)]; k < base[static_cast<size_t>(v) + 1]; ++k)
                        if (best < 0 || std::fabs(heightOf(v, k) - to.y) < std::fabs(heightOf(v, best) - to.y))
                            best = k;
                    if (best < 0 || reached[static_cast<size_t>(best)] || std::fabs(heightOf(v, best) - to.y) > 3.0f)
                        continue;
                    reached[static_cast<size_t>(best)] = 1;
                    queue.push_back({v, best});
                }
        }
        for (size_t k = 0; k < pts.size(); ++k)
        {
            const auto [pj, pi] = cellOf(pts[k].x, pts[k].z);
            if (!g.in(pj, pi))
                continue;
            bool ground = false, hit = false;
            for (int dj = -3; dj <= 3 && !hit; ++dj)
                for (int di = -3; di <= 3 && !hit; ++di)
                {
                    if (!g.in(pj + dj, pi + di))
                        continue;
                    const int c = g.at(pj + dj, pi + di);
                    for (int cs = base[static_cast<size_t>(c)]; cs < base[static_cast<size_t>(c) + 1] && !hit; ++cs)
                    {
                        const float d = pts[k].y - heightOf(c, cs);
                        const bool near = d >= -2.0f && d <= above[k];
                        ground = ground || near;
                        hit = near && reached[static_cast<size_t>(cs)];
                    }
                }
            out[k] = hit ? 1 : ground ? 0 : -1;
        }
        return out;
    }

    // A teleport the walker saw carry the hero (zone link learned): kept for the planner and written to the level's
    // links file, so the next walk and the next session know that door (the player 2026-11-29).
    void collLearnLink(const Vec3 &from, const Vec3 &to)
    {
        for (const auto &[a, b] : g_filePairs)
            if (std::hypot(a.x - from.x, a.z - from.z) < 2.0f)
                return;
        g_filePairs.push_back({from, to});
        if (g_levelKey.empty())
            return;
        std::string safe;
        for (char c : g_levelKey)
            safe += (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') ? c : '_';
        // its own file: the .links file comes from tools\levellinks.py and is replaced on each copy
        const std::wstring file = dir() + L"maps\\" + std::wstring(safe.begin(), safe.end()) + L".learned";
        if (FILE *f = _wfopen(file.c_str(), L"ab"))
        {
            std::fprintf(f, "learned\t%.2f\t%.2f\t%.2f\tlearned\t%.2f\t%.2f\t%.2f\n", from.x, from.y, from.z, to.x, to.y, to.z);
            std::fclose(f);
        }
        log("COLL link learned and saved: %.1f %.1f -> %.1f %.1f", from.x, from.z, to.x, to.z);
    }


    // ---- long routes (2026-11-30, the player: Rohan's goals a kilometre off, the 140 m planning window saw only
    // dead edges and the walker said "Застрял") ----
    // A coarse map of the whole level from its file (2 m cells, up to 3 floor heights each), built once per level;
    // a move to a neighbour cell keeps to a floor within 1.6 m, the level's teleport links are steps, cells dark on
    // the game's minimap cost 3x. Walls are left to the fine planner. The fine plan then aims at the coarse route's
    // farthest point within ~100 m (a "leg") and the walker plans the next leg when it gets there.
    namespace
    {
        constexpr float kCoarse = 2.0f;
        struct Coarse
        {
            std::string key;
            float x0 = 0, z0 = 0;
            int w = 0, h = 0;
            std::vector<std::array<float, 3>> fl;
            std::vector<uint8_t> n;
        } g_coarse;

        void buildCoarse()
        {
            if (g_coarse.key == g_levelKey)
                return;
            g_coarse = Coarse{};
            g_coarse.key = g_levelKey;
            float mnx = 1e30f, mxx = -1e30f, mnz = 1e30f, mxz = -1e30f;
            for (const FileBlock &b : g_file)
                mnx = std::min(mnx, b.mnx), mxx = std::max(mxx, b.mxx), mnz = std::min(mnz, b.mnz), mxz = std::max(mxz, b.mxz);
            if (g_file.empty() || mxx - mnx > 6000 || mxz - mnz > 6000)
                return;
            g_coarse.x0 = std::floor(mnx / kCoarse) * kCoarse - kCoarse;
            g_coarse.z0 = std::floor(mnz / kCoarse) * kCoarse - kCoarse;
            g_coarse.w = static_cast<int>((mxx - g_coarse.x0) / kCoarse) + 3;
            g_coarse.h = static_cast<int>((mxz - g_coarse.z0) / kCoarse) + 3;
            const size_t n = static_cast<size_t>(g_coarse.w) * g_coarse.h;
            g_coarse.fl.assign(n, {0, 0, 0});
            g_coarse.n.assign(n, 0);
            for (const FileBlock &b : g_file)
                for (const Tri &t : b.tris)
                {
                    if (!isFloor(t))
                        continue;
                    float tx0 = 1e30f, tx1 = -1e30f, tz0 = 1e30f, tz1 = -1e30f;
                    for (const auto &q : t.p)
                        tx0 = std::min(tx0, q[0]), tx1 = std::max(tx1, q[0]), tz0 = std::min(tz0, q[2]), tz1 = std::max(tz1, q[2]);
                    const int i0 = std::max(0, static_cast<int>((tx0 - 1.0f - g_coarse.x0) / kCoarse)),
                              i1 = std::min(g_coarse.w - 1, static_cast<int>((tx1 + 1.0f - g_coarse.x0) / kCoarse));
                    const int j0 = std::max(0, static_cast<int>((tz0 - 1.0f - g_coarse.z0) / kCoarse)),
                              j1 = std::min(g_coarse.h - 1, static_cast<int>((tz1 + 1.0f - g_coarse.z0) / kCoarse));
                    for (int j = j0; j <= j1; ++j)
                        for (int i = i0; i <= i1; ++i)
                        {
                            float y;
                            if (!floorAt(t, g_coarse.x0 + (i + 0.5f) * kCoarse, g_coarse.z0 + (j + 0.5f) * kCoarse, y))
                                continue;
                            const size_t c = static_cast<size_t>(j) * g_coarse.w + i;
                            bool dup = false;
                            for (int k = 0; k < g_coarse.n[c]; ++k)
                                dup = dup || std::fabs(g_coarse.fl[c][static_cast<size_t>(k)] - y) < 0.8f;
                            if (!dup && g_coarse.n[c] < 3)
                                g_coarse.fl[c][g_coarse.n[c]++] = y;
                        }
                }
            log("COLL long-route map: %dx%d cells of %.0f m", g_coarse.w, g_coarse.h, kCoarse);
        }

        // The coarse route's point to aim the fine plan at: false when no coarse route (then plan as before).
        bool coarseLeg(const Vec3 &start, const Vec3 &goal, Vec3 &mid, float &left)
        {
            buildCoarse();
            const Coarse &cg = g_coarse;
            if (cg.w == 0)
                return false;
            auto cellOf = [&](float x, float z) {
                return std::make_pair(static_cast<int>(std::floor((z - cg.z0) / kCoarse)), static_cast<int>(std::floor((x - cg.x0) / kCoarse)));
            };
            auto in = [&](int j, int i) { return j >= 0 && i >= 0 && j < cg.h && i < cg.w; };
            const auto [sj, si] = cellOf(start.x, start.z);
            if (!in(sj, si))
                return false;
            const size_t sc = static_cast<size_t>(sj) * cg.w + si;
            int sk = -1;
            for (int k = 0; k < cg.n[sc]; ++k)
                if (std::fabs(cg.fl[sc][static_cast<size_t>(k)] - start.y) <= 2.5f &&
                    (sk < 0 || std::fabs(cg.fl[sc][static_cast<size_t>(k)] - start.y) < std::fabs(cg.fl[sc][static_cast<size_t>(sk)] - start.y)))
                    sk = k;
            if (sk < 0)
                return false;
            // node = cell * 3 + floor
            auto node = [&](size_t c, int k) { return static_cast<int64_t>(c) * 3 + k; };
            std::unordered_map<int64_t, float> dist;
            std::unordered_map<int64_t, int64_t> came;
            using Item = std::pair<float, int64_t>;
            std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
            auto hd = [&](size_t c) {
                const float x = cg.x0 + (static_cast<int>(c % cg.w) + 0.5f) * kCoarse, z = cg.z0 + (static_cast<int>(c / cg.w) + 0.5f) * kCoarse;
                return std::hypot(x - goal.x, z - goal.z);
            };
            const int64_t s0 = node(sc, sk);
            dist[s0] = 0;
            open.push({hd(sc), s0});
            int64_t best = s0, found = -1;
            float bestH = hd(sc);
            size_t visited = 0;
            while (!open.empty() && visited < 600000)
            {
                const auto [pr, u] = open.top();
                open.pop();
                const size_t uc = static_cast<size_t>(u / 3);
                const int uk = static_cast<int>(u % 3);
                const float du = dist[u];
                if (pr > du + hd(uc) + 1e-3f)
                    continue;
                ++visited;
                const float uy = cg.fl[uc][static_cast<size_t>(uk)];
                const float h = hd(uc);
                if (h < bestH)
                    bestH = h, best = u;
                if (h <= 3.0f && goal.y - uy >= -3.0f && goal.y - uy <= 25.0f)
                {
                    found = u;
                    break;
                }
                const int uj = static_cast<int>(uc / cg.w), ui = static_cast<int>(uc % cg.w);
                auto relax = [&](size_t vc, int vk, float step) {
                    const float vx = cg.x0 + (static_cast<int>(vc % cg.w) + 0.5f) * kCoarse,
                                vz = cg.z0 + (static_cast<int>(vc / cg.w) + 0.5f) * kCoarse;
                    float cost = step;
                    if (!g_mini.empty() && miniState(vx, vz) == 0)
                        cost *= 3.0f;
                    const int64_t v = node(vc, vk);
                    const float nd = du + cost;
                    const auto it = dist.find(v);
                    if (it == dist.end() || nd < it->second)
                    {
                        dist[v] = nd;
                        came[v] = u;
                        open.push({nd + hd(vc), v});
                    }
                };
                for (int dj = -1; dj <= 1; ++dj)
                    for (int di = -1; di <= 1; ++di)
                    {
                        if (!dj && !di)
                            continue;
                        if (!in(uj + dj, ui + di))
                            continue;
                        const size_t vc = static_cast<size_t>(uj + dj) * cg.w + (ui + di);
                        for (int k = 0; k < cg.n[vc]; ++k)
                            if (std::fabs(cg.fl[vc][static_cast<size_t>(k)] - uy) <= 1.6f)
                                relax(vc, k, (dj && di) ? 2.83f : 2.0f);
                    }
                const float ux = cg.x0 + (ui + 0.5f) * kCoarse, uz = cg.z0 + (uj + 0.5f) * kCoarse;
                for (int list = 0; list < 2; ++list)
                    for (const auto &[from, to] : list ? g_filePairs : g_pairs)
                    {
                        if (std::hypot(ux - from.x, uz - from.z) > 2.0f || std::fabs(from.y - uy) > 6.0f || linkDead(from))
                            continue;
                        const auto [tj, ti] = cellOf(to.x, to.z);
                        if (!in(tj, ti))
                            continue;
                        const size_t vc = static_cast<size_t>(tj) * cg.w + ti;
                        int vk = -1;
                        for (int k = 0; k < cg.n[vc]; ++k)
                            if (vk < 0 || std::fabs(cg.fl[vc][static_cast<size_t>(k)] - to.y) < std::fabs(cg.fl[vc][static_cast<size_t>(vk)] - to.y))
                                vk = k;
                        if (vk >= 0)
                            relax(vc, vk, 8.0f);
                    }
            }
            const int64_t end = found >= 0 ? found : best;
            if (end == s0)
                return false;
            std::vector<int64_t> path;
            for (int64_t v = end;; v = came[v])
            {
                path.push_back(v);
                if (v == s0)
                    break;
            }
            std::reverse(path.begin(), path.end());
            // the farthest point along the route still within 100 m of the start, before any teleport step
            Vec3 pick = start;
            bool any = false;
            for (size_t k = 1; k < path.size(); ++k)
            {
                const size_t c = static_cast<size_t>(path[k] / 3), pc = static_cast<size_t>(path[k - 1] / 3);
                const float x = cg.x0 + (static_cast<int>(c % cg.w) + 0.5f) * kCoarse, z = cg.z0 + (static_cast<int>(c / cg.w) + 0.5f) * kCoarse;
                const float px = cg.x0 + (static_cast<int>(pc % cg.w) + 0.5f) * kCoarse, pz = cg.z0 + (static_cast<int>(pc / cg.w) + 0.5f) * kCoarse;
                if (std::hypot(x - px, z - pz) > 6.0f) // a teleport: aim at its entry, the walker steps in
                {
                    pick = {px, cg.fl[pc][static_cast<size_t>(path[k - 1] % 3)], pz};
                    // the link's own entry point, not the 2 m cell's centre (Rohan's To_SEvillage1 sits 1.8 m off its
                    // cell's centre and the walker "arrived" there without stepping in, 02:38)
                    for (int list = 0; list < 2; ++list)
                        for (const auto &[from, to] : list ? g_filePairs : g_pairs)
                            if (std::hypot(from.x - px, from.z - pz) < 2.2f && !linkDead(from))
                                pick.x = from.x, pick.z = from.z;
                    if (std::hypot(pick.x - start.x, pick.z - start.z) < 1.5f)
                    {
                        // standing in it already: a teleport fires on entering, so step 8 m out first (Rohan's
                        // south warp, 02:07); the next leg walks back in
                        float dx = start.x - pick.x, dz = start.z - pick.z;
                        const float d = std::hypot(dx, dz);
                        if (d < 0.5f)
                            dx = 1, dz = 0;
                        else
                            dx /= d, dz /= d;
                        pick = {start.x + dx * 8.0f, start.y, start.z + dz * 8.0f};
                    }
                    any = true;
                    break;
                }
                if (std::hypot(x - start.x, z - start.z) > 100.0f)
                    break;
                pick = {x, cg.fl[c][static_cast<size_t>(path[k] % 3)], z};
                any = true;
            }
            if (!any)
                return false;
            mid = pick;
            left = std::hypot(goal.x - mid.x, goal.z - mid.z);
            log("COLL long route: %zu coarse cells%s, leg to %.1f %.1f, %.0f m left (%zu visited)", path.size(),
                found >= 0 ? "" : " (to the nearest reachable)", mid.x, mid.z, left, visited);
            return true;
        }
    }

    CollPlan collPlan(const Vec3 &start, const Vec3 &goalIn, std::string &why, const std::vector<Vec3> &avoid)
    {
        // far goals: a leg of the long route first
        Vec3 legMid;
        float legLeft = 0;
        const bool leg = g_fullMap && !g_file.empty() && std::hypot(goalIn.x - start.x, goalIn.z - start.z) > 110.0f &&
                         coarseLeg(start, goalIn, legMid, legLeft);
        CollPlan plan = collPlanFine(start, leg ? legMid : goalIn, why, avoid);
        // The grid keeps ONE floor height per cell, the one its cheapest path came with: a cost that changes the
        // order cells are reached in can give a bridge deck's cells the river bank's height under it, and the deck is
        // then out of reach (Rohan 21:19-21:26: to Trigger_Bridge2 "to the loaded edge, 212 m" with the old 6 m
        // squares round link entries, "to the goal, 78 m" without; the deck is the only way west). Until the planner
        // keeps every floor per cell: with no way to the goal, try again with the exact trigger boxes only, then
        // also without the bump-learned walls (a fight's enemies on the narrow bridge were learned as walls, 21:15).
        if (!plan.toGoal)
        {
            std::string why2;
            g_noSquares = true;
            CollPlan again = collPlanFine(start, leg ? legMid : goalIn, why2, avoid);
            if (!again.toGoal)
            {
                g_ignoreLearned = true;
                again = collPlanFine(start, leg ? legMid : goalIn, why2, avoid);
                g_ignoreLearned = false;
                why2 += ", bump-learned walls ignored";
            }
            g_noSquares = false;
            if (again.toGoal)
            {
                plan = std::move(again);
                why = why2 + ", link squares off (boxes kept)";
            }
        }
        // Just out of a teleport: the arrival can sit a few centimetres off the return trigger (Rohan's PIW_Bridge
        // is 3 cm west of Trigger_SEvillage's thin box, which reaches 1.4 m across and 9 m along; a first step south
        // threw the hero back to the village, 03:39). So the first waypoint is 2 m straight away from that entry
        // when the route would set off toward it.
        if (!plan.route.empty())
            for (const auto &[from, to] : g_filePairs)
            {
                const float dx = start.x - from.x, dz = start.z - from.z, d = std::hypot(dx, dz);
                if (d < 2.5f && d > 0.05f && std::hypot(goalIn.x - from.x, goalIn.z - from.z) > 6.0f)
                {
                    const Vec3 &w = plan.route.front();
                    if ((w.x - start.x) * dx + (w.z - start.z) * dz < 0.8f * d * std::hypot(w.x - start.x, w.z - start.z))
                        plan.route.insert(plan.route.begin(), Vec3{start.x + dx / d * 2.0f, start.y, start.z + dz / d * 2.0f});
                    break;
                }
            }
        if (leg)
        {
            plan.leg = true;
            plan.left += legLeft;
            plan.toGoal = false;
            why = "long route leg: " + why;
        }
        return plan;
    }

    // A teleport's entry the hero has stood at for 4 s without being carried: dead for now (see g_deadLinks).
    void collWatchLinks(const Vec3 &hero)
    {
        static Vec3 at;
        static uint32_t since = 0;
        static bool near = false;
        const Vec3 *entry = nullptr;
        for (int list = 0; list < 2 && !entry; ++list)
            for (const auto &[from, to] : list ? g_filePairs : g_pairs)
                if (std::hypot(hero.x - from.x, hero.z - from.z) < 2.5f && std::hypot(hero.x - to.x, hero.z - to.z) > 6.0f &&
                    !linkDead(from))
                {
                    entry = &from;
                    break;
                }
        if (!entry)
        {
            near = false;
            return;
        }
        if (!near || std::hypot(at.x - entry->x, at.z - entry->z) > 0.5f)
        {
            near = true;
            at = *entry;
            since = gameFrame();
            return;
        }
        if (gameFrame() - since > 240)
        {
            g_deadLinks.push_back({at, gameFrame()});
            log("COLL teleport at %.1f %.1f did not fire: left out of routes for 10 minutes", at.x, at.z);
            near = false;
        }
    }
}
