#pragma once
#include "types.hpp"
#include "world.hpp"
#include <string>
#include <vector>
#include <functional>

// ---------------------------------------------------------------------------
// environment.hpp — Loads a pre-defined block layout into a World
//
// Each environment:
//  • fills the voxel grid with its characteristic blocks
//  • defines named spawn points for avatars
//  • declares its social "mode" (solo / lecture / discussion)
// ---------------------------------------------------------------------------

struct SpawnPoint {
    std::string label;  // e.g. "desk_1", "seat_3"
    Vec3i       pos;    // grid position (surface z is filled in at load time)
};

struct EnvironmentDef {
    EnvironmentType type;
    std::string     name;
    std::string     description;
    std::vector<SpawnPoint> spawns;
};

class Environment {
public:
    // Build and return the World for the given type
    static World build(EnvironmentType type);

    // Metadata about each environment
    static EnvironmentDef metaFor(EnvironmentType type);

private:
    // ── Layout builders ────────────────────────────────────────────────────
    static void buildLibrary   (World& w);
    static void buildClassroom (World& w);
    static void buildRoundTable(World& w);

    // ── Shared helpers ─────────────────────────────────────────────────────
    static void placePerimeterWalls(World& w,
                                    int x0, int y0, int x1, int y1,
                                    int zFloor, int zCeil,
                                    BlockType wallBlock);

    static void placeDesk(World& w, int x, int y, int z);
    static void placeChair(World& w, int x, int y, int z);
    static void placeLamp (World& w, int x, int y, int z);
};
