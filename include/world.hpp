#pragma once
#include "types.hpp"
#include <array>
#include <optional>

// ---------------------------------------------------------------------------
// world.hpp — Voxel grid: a 3-D array of blocks
// ---------------------------------------------------------------------------

class World {
public:
    // Flat 3-D array stored as [z][y][x]
    using Grid = std::array<
        std::array<
            std::array<BlockType, Config::WORLD_X>,
        Config::WORLD_Y>,
    Config::WORLD_Z>;

    World();

    // Block accessors
    BlockType   get(int x, int y, int z) const;
    void        set(int x, int y, int z, BlockType b);

    bool        inBounds(int x, int y, int z) const;

    // Find the topmost solid block at (x, y); returns z or -1
    int         surfaceZ(int x, int y) const;

    // True if an avatar can walk to this position (air above solid)
    bool        isWalkable(int x, int y) const;

    const Grid& grid() const { return grid_; }

private:
    Grid grid_;

    void fillFloor(int z, int x0, int y0, int x1, int y1, BlockType b);
    void fillWall (int x, int y0, int y1, int z0, int z1, BlockType b, bool alongX);
};
