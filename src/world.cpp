#include "world.hpp"
#include <algorithm>

// ---------------------------------------------------------------------------
// world.cpp
// ---------------------------------------------------------------------------

World::World() {
    // Zero-initialize to AIR
    for (auto& layer : grid_)
        for (auto& row : layer)
            row.fill(BlockType::AIR);
}

// ── Accessors ───────────────────────────────────────────────────────────────

bool World::inBounds(int x, int y, int z) const {
    return x >= 0 && x < Config::WORLD_X
        && y >= 0 && y < Config::WORLD_Y
        && z >= 0 && z < Config::WORLD_Z;
}

BlockType World::get(int x, int y, int z) const {
    if (!inBounds(x, y, z)) return BlockType::AIR;
    return grid_[z][y][x];
}

void World::set(int x, int y, int z, BlockType b) {
    if (inBounds(x, y, z)) grid_[z][y][x] = b;
}

int World::surfaceZ(int x, int y) const {
    for (int z = Config::WORLD_Z - 1; z >= 0; --z)
        if (get(x, y, z) != BlockType::AIR)
            return z;
    return -1;
}

bool World::isWalkable(int x, int y) const {
    int sz = surfaceZ(x, y);
    if (sz < 0) return false;
    // Must have at least 2 air blocks above surface for avatar to stand
    return (sz + 1 < Config::WORLD_Z && get(x, y, sz + 1) == BlockType::AIR);
}

// ── Helpers ─────────────────────────────────────────────────────────────────

void World::fillFloor(int z, int x0, int y0, int x1, int y1, BlockType b) {
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            set(x, y, z, b);
}

// alongX=true  → wall runs parallel to X axis at fixed y
// alongX=false → wall runs parallel to Y axis at fixed x
void World::fillWall(int coord, int start, int end, int z0, int z1,
                     BlockType b, bool alongX) {
    for (int z = z0; z <= z1; ++z)
        for (int i = start; i <= end; ++i) {
            if (alongX) set(i, coord, z, b);
            else        set(coord, i, z, b);
        }
}
