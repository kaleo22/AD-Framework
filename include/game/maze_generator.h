#pragma once

#include <array>
#include <cstdint>
#include <cstdlib>
#include <queue>
#include <random>
#include <vector>
#include "game/build_map.h"
#include "game/game_state.h"

struct MazeLayout { Map map; Position base1, base2, flag1, flag2; };
struct CaptureDistances {
    int player1, player2;
    int difference() const { return std::abs(player1 - player2); }
};

namespace maze_detail {
constexpr int W = Map::width_, H = Map::height_;
constexpr Position DIRS[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

inline bool inside(int x, int y) { return x > 0 && x < W - 1 && y > 0 && y < H - 1; }
inline bool walkable(const Map& m, int x, int y) {
    auto s = describeCell(m.getCell(x, y)).surface;
    return s == CellState::Ground || s == CellState::Base;
}
inline int openNeighbors(const Map& m, int x, int y) {
    int n = 0;
    for (auto d : DIRS) n += walkable(m, x + d.x, y + d.y);
    return n;
}
inline Position placeNear(Map& m, Position corner, CellState state) {
    Position best{1, 1};
    int bestDist = W + H;
    for (int y = 1; y < H - 1; ++y)
        for (int x = 1; x < W - 1; ++x)
            if (int d = std::abs(x - corner.x) + std::abs(y - corner.y);
                m.getCell(x, y) == CellState::Ground && d < bestDist) {
                best = {x, y};
                bestDist = d;
            }
    m.setCell(best.x, best.y, state);
    return best;
}
inline int shortestPath(const Map& m, Position start, Position goal) {
    std::array<std::array<int, W>, H> dist;
    for (auto& row : dist) row.fill(-1);
    std::queue<Position> q;
    q.push(start);
    dist[start.y][start.x] = 0;
    while (!q.empty()) {
        const Position p = q.front(); q.pop();
        if (p == goal) return dist[p.y][p.x];
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if (walkable(m, p.x + dx, p.y + dy) && dist[p.y + dy][p.x + dx] < 0) {
                    dist[p.y + dy][p.x + dx] = dist[p.y][p.x] + 1;
                    q.push({p.x + dx, p.y + dy});
                }
    }
    return -1;
}
} // namespace maze_detail

inline MazeLayout generateBraidedMaze(std::uint32_t seed) {
    using namespace maze_detail;
    std::mt19937 rng(seed);
    MazeLayout layout;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) layout.map.setCell(x, y, CellState::Wall);

    std::vector<Position> stack{{1, 1}};
    layout.map.setCell(1, 1, CellState::Ground);
    while (!stack.empty()) {
        std::vector<Position> next;
        for (auto d : DIRS) {
            const int nx = stack.back().x + d.x, ny = stack.back().y + d.y;
            if (inside(nx, ny) && !walkable(layout.map, nx, ny) && openNeighbors(layout.map, nx, ny) == 1)
                next.push_back({nx, ny});
        }
        if (next.empty()) stack.pop_back();
        else {
            const Position p = next[rng() % next.size()];
            layout.map.setCell(p.x, p.y, CellState::Ground);
            stack.push_back(p);
        }
    }
    for (int y = 1; y < H - 1; ++y)
        for (int x = 1; x < W - 1; ++x)
            if (walkable(layout.map, x, y) && openNeighbors(layout.map, x, y) == 1 && (rng() % 2 == 0))
                for (int i = 0, off = static_cast<int>(rng() % 4); i < 4; ++i) {
                    const Position d = DIRS[(off + i) % 4];
                    if (inside(x + d.x, y + d.y) && !walkable(layout.map, x + d.x, y + d.y)
                        && walkable(layout.map, x + 2 * d.x, y + 2 * d.y)) {
                        layout.map.setCell(x + d.x, y + d.y, CellState::Ground);
                        break;
                    }
                }
    layout.base1 = placeNear(layout.map, {1, 1}, CellState::Base);
    layout.base2 = placeNear(layout.map, {W - 2, H - 2}, CellState::Base);
    layout.flag1 = placeNear(layout.map, {1, H - 2}, CellState::GroundFlag1);
    layout.flag2 = placeNear(layout.map, {W - 2, 1}, CellState::GroundFlag2);
    return layout;
}
inline CaptureDistances measureCaptureDistances(const MazeLayout& layout) {
    return {2 * maze_detail::shortestPath(layout.map, layout.base1, layout.flag2),
            2 * maze_detail::shortestPath(layout.map, layout.base2, layout.flag1)};
}
