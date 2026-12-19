#ifndef DEMETER_ASTAR_HPP
#define DEMETER_ASTAR_HPP

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <vector>

namespace demeter {

struct GridPoint {
    int x;
    int y;
    bool operator==(const GridPoint& other) const { return x == other.x && y == other.y; }
    bool operator!=(const GridPoint& other) const { return !(*this == other); }
};

namespace detail {
struct QueueEntry {
    int x;
    int y;
    float f;
    bool operator>(const QueueEntry& other) const { return f > other.f; }
};

inline float manhattan(int x1, int y1, int x2, int y2) {
    return static_cast<float>(std::abs(x1 - x2) + std::abs(y1 - y2));
}
}  // namespace detail

/**
 * Value-safe, memory-leak-free 4-directional A* pathfinder on a rectangular grid.
 * Returns a sequence of GridPoints from start to goal (inclusive), or empty if unreachable.
 * `blocked[x][y] == true` marks an impassable obstacle cell (optional).
 */
inline std::vector<GridPoint> findPathAStar(
    int width,
    int height,
    GridPoint start,
    GridPoint goal,
    const std::vector<std::vector<bool>>& blocked = {}
) {
    if (width <= 0 || height <= 0) return {};
    auto inBounds = [&](int x, int y) { return x >= 0 && x < width && y >= 0 && y < height; };
    auto isBlocked = [&](int x, int y) {
        return !blocked.empty() && x < static_cast<int>(blocked.size()) &&
               y < static_cast<int>(blocked[x].size()) && blocked[x][y];
    };

    if (!inBounds(start.x, start.y) || !inBounds(goal.x, goal.y)) return {};
    if (isBlocked(start.x, start.y) || isBlocked(goal.x, goal.y)) return {};
    if (start == goal) return {start};

    const float INF = std::numeric_limits<float>::infinity();
    std::vector<std::vector<float>> gScore(width, std::vector<float>(height, INF));
    std::vector<std::vector<bool>> closed(width, std::vector<bool>(height, false));
    std::vector<std::vector<GridPoint>> parent(width, std::vector<GridPoint>(height, {-1, -1}));

    std::priority_queue<detail::QueueEntry, std::vector<detail::QueueEntry>, std::greater<detail::QueueEntry>> openSet;
    gScore[start.x][start.y] = 0.0f;
    openSet.push({start.x, start.y, detail::manhattan(start.x, start.y, goal.x, goal.y)});

    const int dx[4] = {1, 0, -1, 0};
    const int dy[4] = {0, 1, 0, -1};

    while (!openSet.empty()) {
        detail::QueueEntry cur = openSet.top();
        openSet.pop();
        if (closed[cur.x][cur.y]) continue;
        closed[cur.x][cur.y] = true;

        if (cur.x == goal.x && cur.y == goal.y) {
            std::vector<GridPoint> path;
            GridPoint step = goal;
            while (step.x != -1 && step.y != -1) {
                path.push_back(step);
                if (step == start) break;
                step = parent[step.x][step.y];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];
            if (!inBounds(nx, ny) || closed[nx][ny] || isBlocked(nx, ny)) continue;
            float tentativeG = gScore[cur.x][cur.y] + 1.0f;
            if (tentativeG < gScore[nx][ny]) {
                gScore[nx][ny] = tentativeG;
                parent[nx][ny] = {cur.x, cur.y};
                float fScore = tentativeG + detail::manhattan(nx, ny, goal.x, goal.y);
                openSet.push({nx, ny, fScore});
            }
        }
    }

    return {};
}

}  // namespace demeter

#endif  // DEMETER_ASTAR_HPP
