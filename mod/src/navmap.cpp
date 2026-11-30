#include "navmap.h"
#include "collnav.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <unordered_map>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace acc
{
    namespace
    {
        constexpr float kStep = 1.0f;   // metres between recorded nodes
        constexpr float kMerge = 0.7f;  // a new point this close to a known node reuses it
        constexpr float kLink = 3.0f;   // longer jumps (loads, teleports, battles) are not edges
        constexpr float kCell = 4.0f;
        constexpr float kFloor = 2.5f;  // height difference that makes another floor

        std::string level;
        std::vector<Vec3> nodes;
        std::vector<std::set<int>> edges;
        std::vector<bool> walked;       // node or one of its edges came from this player's walking
        std::set<std::pair<int, int>> walkedEdges;
        std::unordered_map<int64_t, std::vector<int>> grid;
        int last = -1;
        bool dirty = false;
        std::set<std::pair<int, int>> blockedCells; // learned walls (0.5 m cells)
        uint64_t savedAt = 0;

        int64_t cellKey(int cx, int cz) { return (static_cast<int64_t>(cx) << 32) ^ static_cast<uint32_t>(cz); }
        int64_t keyOf(float x, float z)
        {
            return cellKey(static_cast<int>(std::floor(x / kCell)), static_cast<int>(std::floor(z / kCell)));
        }

        int add(const Vec3 &p)
        {
            nodes.push_back(p);
            edges.emplace_back();
            walked.push_back(false);
            grid[keyOf(p.x, p.z)].push_back(static_cast<int>(nodes.size()) - 1);
            return static_cast<int>(nodes.size()) - 1;
        }

        int nearest(const Vec3 &p, float radius, float *dist = nullptr)
        {
            const int cx = static_cast<int>(std::floor(p.x / kCell)), cz = static_cast<int>(std::floor(p.z / kCell));
            const int r = static_cast<int>(std::ceil(radius / kCell));
            int best = -1;
            float bestD = radius;
            for (int dx = -r; dx <= r; ++dx)
                for (int dz = -r; dz <= r; ++dz)
                {
                    const auto it = grid.find(cellKey(cx + dx, cz + dz));
                    if (it == grid.end())
                        continue;
                    for (int i : it->second)
                    {
                        const Vec3 &q = nodes[static_cast<size_t>(i)];
                        if (std::fabs(q.y - p.y) > kFloor)
                            continue;
                        const float d = std::hypot(q.x - p.x, q.z - p.z);
                        if (d <= bestD)
                            bestD = d, best = i;
                    }
                }
            if (dist)
                *dist = bestD;
            return best;
        }

        void link(int a, int b, bool mine)
        {
            if (a == b)
                return;
            edges[static_cast<size_t>(a)].insert(b);
            edges[static_cast<size_t>(b)].insert(a);
            if (mine)
                walkedEdges.insert({std::min(a, b), std::max(a, b)});
        }

        std::wstring path(const std::string &key, bool mine)
        {
            std::string safe;
            for (char c : key)
                safe += (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') ? c : '_';
            const std::wstring dirPath = dir() + L"maps\\";
            CreateDirectoryW(dirPath.c_str(), nullptr);
            return dirPath + std::wstring(safe.begin(), safe.end()) + (mine ? L".walked.json" : L".json");
        }

        // {"nodes": [[x, y, z], ...], "edges": [[a, b], ...]} (navmap.py's format): numbers in order.
        bool load(const std::wstring &file, bool mine)
        {
            FILE *in = _wfopen(file.c_str(), L"rb");
            if (!in)
                return false;
            std::string text;
            char chunk[65536];
            for (size_t n; (n = std::fread(chunk, 1, sizeof(chunk), in)) > 0;)
                text.append(chunk, n);
            std::fclose(in);
            const size_t e = text.find("\"edges\""), bl = text.find("\"blocked\"");
            if (text.find("\"nodes\"") == std::string::npos || e == std::string::npos)
                return false;
            auto numbers = [&](size_t from, size_t to)
            {
                std::vector<double> v;
                for (size_t i = from; i < to;)
                {
                    const char c = text[i];
                    if ((c >= '0' && c <= '9') || c == '-' || c == '.')
                    {
                        char *end = nullptr;
                        v.push_back(std::strtod(text.c_str() + i, &end));
                        i = static_cast<size_t>(end - text.c_str());
                    }
                    else
                        ++i;
                }
                return v;
            };
            const auto n = numbers(text.find("\"nodes\""), e),
                       ed = numbers(e, bl == std::string::npos ? text.size() : bl);
            // "blocked" cells of older builds are not loaded: learned blocks last one walk (navmapClearBlocks).
            std::vector<int> index; // file node -> graph node (merged with what is loaded)
            for (size_t i = 0; i + 2 < n.size(); i += 3)
            {
                const Vec3 p{static_cast<float>(n[i]), static_cast<float>(n[i + 1]), static_cast<float>(n[i + 2])};
                const int closeTo = nearest(p, 0.3f);
                const int k = closeTo >= 0 ? closeTo : add(p);
                if (mine)
                    walked[static_cast<size_t>(k)] = true;
                index.push_back(k);
            }
            for (size_t i = 0; i + 1 < ed.size(); i += 2)
            {
                const size_t a = static_cast<size_t>(ed[i]), b = static_cast<size_t>(ed[i + 1]);
                if (a < index.size() && b < index.size())
                    link(index[a], index[b], mine);
            }
            log("NAV %s: %zu nodes, %zu edges from %s", level.c_str(), index.size(), ed.size() / 2,
                utf8(file).c_str());
            return true;
        }
    }

    void navmapSave()
    {
        if (level.empty() || !dirty)
            return;
        // This player's walking only: the nodes it touched (renumbered) and its edges.
        std::map<int, int> number;
        std::string out = "{\"nodes\": [";
        auto num = [&](int k)
        {
            const auto it = number.find(k);
            if (it != number.end())
                return it->second;
            const int n = static_cast<int>(number.size());
            number[k] = n;
            char b[96];
            const Vec3 &p = nodes[static_cast<size_t>(k)];
            std::snprintf(b, sizeof(b), "%s[%.2f, %.2f, %.2f]", n ? ", " : "", p.x, p.y, p.z);
            out += b;
            return n;
        };
        for (size_t k = 0; k < nodes.size(); ++k)
            if (walked[k])
                num(static_cast<int>(k));
        std::vector<std::pair<int, int>> pairs;
        for (const auto &[a, b] : walkedEdges)
            pairs.emplace_back(num(a), num(b));
        out += "], \"edges\": [";
        for (size_t i = 0; i < pairs.size(); ++i)
        {
            char b[48];
            std::snprintf(b, sizeof(b), "%s[%d, %d]", i ? ", " : "", pairs[i].first, pairs[i].second);
            out += b;
        }
        out += "]}\n";
        const std::wstring file = path(level, true), tmp = file + L".tmp";
        if (FILE *f = _wfopen(tmp.c_str(), L"wb"))
        {
            std::fwrite(out.data(), 1, out.size(), f);
            std::fclose(f);
        }
        MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
        dirty = false;
        savedAt = GetTickCount64();
        log("NAV saved %s: %zu walked nodes, %zu walked edges", level.c_str(), number.size(), pairs.size());
    }

    void navmapLevel(const std::string &key)
    {
        if (key == level)
            return;
        navmapSave();
        level = key;
        collSetLevel(key);
        nodes.clear();
        edges.clear();
        walked.clear();
        walkedEdges.clear();
        grid.clear();
        blockedCells.clear();
        last = -1;
        if (key.empty())
            return;
        const bool baked = load(path(key, false), false), mine = load(path(key, true), true);
        log("NAV level %s: %zu nodes (%s%s)", key.c_str(), nodes.size(), baked ? "baked" : "no baked map",
            mine ? ", walked" : "");
    }

    void navmapRecord(const Vec3 &p)
    {
        if (level.empty() || !std::isfinite(p.x))
            return;
        if (last >= 0)
        {
            const Vec3 &q = nodes[static_cast<size_t>(last)];
            const float d = std::sqrt((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y) + (p.z - q.z) * (p.z - q.z));
            if (d < kStep)
                return;
            if (d > kLink)
                last = -1; // a jump: a new trail
        }
        const int closeTo = nearest(p, kMerge);
        const int i = closeTo >= 0 ? closeTo : add(p);
        walked[static_cast<size_t>(i)] = true;
        if (last >= 0 && last != i)
            link(i, last, true);
        last = i;
        dirty = true;
    }

    void navmapJump() { last = -1; }

    std::vector<std::pair<Vec3, Vec3>> navmapSegments(float x0, float z0, float x1, float z1)
    {
        std::vector<std::pair<Vec3, Vec3>> out;
        auto inside = [&](const Vec3 &p) { return p.x >= x0 && p.x <= x1 && p.z >= z0 && p.z <= z1; };
        for (size_t a = 0; a < nodes.size(); ++a)
            for (int b : edges[a])
            {
                const Vec3 &p = nodes[a], &q = nodes[static_cast<size_t>(b)];
                // A recorded step is about a metre; longer ones were jumps (teleports 1.3 m short of a target, the PCSX2
                // route's tests), some of them across walls.
                if (static_cast<int>(a) < b && (inside(p) || inside(q)) && std::hypot(q.x - p.x, q.z - p.z) <= 1.6f)
                    out.emplace_back(p, q);
            }
        return out;
    }

    void navmapBlock(float x, float z)
    {
        if (level.empty())
            return;
        blockedCells.insert({static_cast<int>(std::floor(x / 0.5f)), static_cast<int>(std::floor(z / 0.5f))});
    }

    void navmapClearBlocks() { blockedCells.clear(); }

    bool navmapBlocked(int cellX, int cellZ) { return blockedCells.count({cellX, cellZ}) != 0; }

    void navmapTick()
    {
        if (dirty && GetTickCount64() - savedAt > 30000)
            navmapSave();
    }

    size_t navmapSize() { return nodes.size(); }

    std::vector<Vec3> navmapRoute(const Vec3 &start, const Vec3 &goal)
    {
        float d0 = 0;
        const int a = nearest(start, 4.0f, &d0);
        if (a < 0)
            return {};
        std::vector<float> dist(nodes.size(), 1e30f);
        std::vector<int> came(nodes.size(), -1);
        using Item = std::pair<float, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
        dist[static_cast<size_t>(a)] = 0;
        open.push({0, a});
        while (!open.empty())
        {
            const auto [c, i] = open.top();
            open.pop();
            if (c > dist[static_cast<size_t>(i)])
                continue;
            for (int j : edges[static_cast<size_t>(i)])
            {
                const Vec3 &p = nodes[static_cast<size_t>(i)], &q = nodes[static_cast<size_t>(j)];
                if (std::hypot(q.x - p.x, q.z - p.z) > 1.6f)
                    continue;
                const float cj = c + std::sqrt((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y) + (p.z - q.z) * (p.z - q.z));
                if (cj < dist[static_cast<size_t>(j)])
                {
                    dist[static_cast<size_t>(j)] = cj;
                    came[static_cast<size_t>(j)] = i;
                    open.push({cj, j});
                }
            }
        }
        // The reached node nearest the goal (within 6 m: the shortest way there among those).
        auto flat = [&](int i)
        {
            const Vec3 &q = nodes[static_cast<size_t>(i)];
            return std::hypot(q.x - goal.x, q.z - goal.z);
        };
        int b = -1;
        for (size_t i = 0; i < nodes.size(); ++i)
        {
            if (dist[i] >= 1e29f)
                continue;
            const int k = static_cast<int>(i);
            if (b < 0)
            {
                b = k;
                continue;
            }
            const bool kIn = flat(k) <= 6.0f, bIn = flat(b) <= 6.0f;
            if (kIn != bIn ? kIn : (kIn ? dist[i] < dist[static_cast<size_t>(b)] : flat(k) < flat(b)))
                b = k;
        }
        const float here = std::hypot(start.x - goal.x, start.z - goal.z);
        if (b < 0 || b == a || flat(b) > here - 3.0f)
            return {};
        std::vector<Vec3> route;
        for (int k = b; k >= 0; k = came[static_cast<size_t>(k)])
            route.push_back(nodes[static_cast<size_t>(k)]);
        std::reverse(route.begin(), route.end());
        return route;
    }

    std::vector<Vec3> navmapFrontier(const Vec3 &from, size_t max)
    {
        std::vector<std::pair<float, Vec3>> found;
        for (size_t i = 0; i < nodes.size(); ++i)
            if (edges[i].size() <= 1)
                found.emplace_back(std::hypot(nodes[i].x - from.x, nodes[i].z - from.z), nodes[i]);
        std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        std::vector<Vec3> out;
        for (size_t i = 0; i < found.size() && i < max; ++i)
            out.push_back(found[i].second);
        return out;
    }
}
