#include "../firmware/common/astar.hpp"

#include <cassert>
#include <iostream>
#include <vector>

using demeter::GridPoint;
using demeter::findPathAStar;

int main() {
    // 1. Basic open 3x3 grid: shortest Manhattan path length is 5 nodes (4 steps)
    auto path = findPathAStar(3, 3, {0, 0}, {2, 2});
    assert(path.size() == 5);
    assert(path.front() == (GridPoint{0, 0}));
    assert(path.back() == (GridPoint{2, 2}));
    for (size_t i = 1; i < path.size(); i++) {
        int manhattan = std::abs(path[i].x - path[i - 1].x) + std::abs(path[i].y - path[i - 1].y);
        assert(manhattan == 1);
    }

    // 2. Start == Goal returns single-point path
    auto trivial = findPathAStar(3, 3, {1, 1}, {1, 1});
    assert(trivial.size() == 1 && trivial[0] == (GridPoint{1, 1}));

    // 3. Obstacle avoidance on a 4x4 grid
    std::vector<std::vector<bool>> blocked(4, std::vector<bool>(4, false));
    blocked[1][0] = true;
    blocked[1][1] = true;
    blocked[1][2] = true;  // wall forcing detour via (1, 3)
    auto detour = findPathAStar(4, 4, {0, 0}, {2, 0}, blocked);
    assert(!detour.empty());
    assert(detour.front() == (GridPoint{0, 0}));
    assert(detour.back() == (GridPoint{2, 0}));
    for (const auto& pt : detour) {
        assert(!blocked[pt.x][pt.y]);
    }

    // 4. Completely blocked goal returns empty path
    blocked[1][3] = true;
    auto impossible = findPathAStar(4, 4, {0, 0}, {2, 0}, blocked);
    assert(impossible.empty());

    // 5. Out-of-bounds coordinates return empty path safely
    assert(findPathAStar(3, 3, {-1, 0}, {2, 2}).empty());
    assert(findPathAStar(3, 3, {0, 0}, {5, 5}).empty());

    std::cout << "All Demeter A* pathfinding unit tests passed!" << std::endl;
    return 0;
}
