#include "environment.hpp"

// ---------------------------------------------------------------------------
// environment.cpp — Block layouts for all three study environments
//
//  Grid origin (0,0) is the top-left corner of the world.
//  Z=0 is the ground layer; blocks stack upward.
//
// ── Legend ──────────────────────────────────────────────────────────────────
//  STONE      → structural floor / walls
//  CARPET     → soft study floor
//  WOOD       → furniture frames
//  DESK       → desk surface
//  BOOKSHELF  → library walls / room dividers
//  WHITEBOARD → classroom front
//  CHALKBOARD → round-table board
//  LAMP       → overhead lights (decorative)
//  PLANT      → corner plants
// ---------------------------------------------------------------------------

World Environment::build(EnvironmentType type) {
    World w;
    switch (type) {
        case EnvironmentType::LIBRARY:    buildLibrary(w);    break;
        case EnvironmentType::CLASSROOM:  buildClassroom(w);  break;
        case EnvironmentType::ROUND_TABLE:buildRoundTable(w); break;
    }
    return w;
}

EnvironmentDef Environment::metaFor(EnvironmentType type) {
    switch (type) {
        case EnvironmentType::LIBRARY:
            return {
                type, "Library",
                "Quiet solo study. Bookshelves line the walls; individual "
                "reading desks fill the floor.",
                {
                    {"desk_A1", {3,  3,  1}},
                    {"desk_A2", {6,  3,  1}},
                    {"desk_A3", {9,  3,  1}},
                    {"desk_B1", {3,  7,  1}},
                    {"desk_B2", {6,  7,  1}},
                    {"desk_B3", {9,  7,  1}},
                    {"desk_C1", {3, 11,  1}},
                    {"desk_C2", {6, 11,  1}},
                    {"desk_C3", {9, 11,  1}},
                }
            };

        case EnvironmentType::CLASSROOM:
            return {
                type, "Classroom",
                "Lecture-style layout. Rows of desks face a whiteboard; "
                "one avatar can stand at the board.",
                {
                    {"board",    {2,  6,  1}},
                    {"row1_s1",  {5,  4,  1}},
                    {"row1_s2",  {8,  4,  1}},
                    {"row1_s3", {11,  4,  1}},
                    {"row2_s1",  {5,  7,  1}},
                    {"row2_s2",  {8,  7,  1}},
                    {"row2_s3", {11,  7,  1}},
                    {"row3_s1",  {5, 10,  1}},
                    {"row3_s2",  {8, 10,  1}},
                    {"row3_s3", {11, 10,  1}},
                }
            };

        case EnvironmentType::ROUND_TABLE:
            return {
                type, "Round Table",
                "Open discussion mode. Avatars sit around a central table; "
                "everyone can see and react to each other.",
                {
                    {"seat_N",  {9,  4,  1}},
                    {"seat_NE",{12,  6,  1}},
                    {"seat_E", {13,  9,  1}},
                    {"seat_SE",{12, 12,  1}},
                    {"seat_S",  {9, 14,  1}},
                    {"seat_SW", {6, 12,  1}},
                    {"seat_W",  {5,  9,  1}},
                    {"seat_NW", {6,  6,  1}},
                }
            };
    }
    return {};
}

// ── Shared helpers ──────────────────────────────────────────────────────────

void Environment::placePerimeterWalls(World& w,
                                      int x0, int y0, int x1, int y1,
                                      int zFloor, int zCeil,
                                      BlockType wallBlock) {
    // Floor
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            w.set(x, y, zFloor, wallBlock);

    // Four walls (height zFloor+1 to zCeil)
    for (int z = zFloor + 1; z <= zCeil; ++z) {
        for (int x = x0; x <= x1; ++x) {
            w.set(x, y0, z, wallBlock);
            w.set(x, y1, z, wallBlock);
        }
        for (int y = y0 + 1; y < y1; ++y) {
            w.set(x0, y, z, wallBlock);
            w.set(x1, y, z, wallBlock);
        }
    }
}

// Desk = 1 block wide wood frame + desk-surface on top
void Environment::placeDesk(World& w, int x, int y, int z) {
    w.set(x,     y,     z,     BlockType::WOOD);
    w.set(x + 1, y,     z,     BlockType::WOOD);
    w.set(x,     y + 1, z,     BlockType::WOOD);
    w.set(x + 1, y + 1, z,     BlockType::WOOD);
    w.set(x,     y,     z + 1, BlockType::DESK);
    w.set(x + 1, y,     z + 1, BlockType::DESK);
    w.set(x,     y + 1, z + 1, BlockType::DESK);
    w.set(x + 1, y + 1, z + 1, BlockType::DESK);
}

void Environment::placeChair(World& w, int x, int y, int z) {
    w.set(x, y, z,     BlockType::WOOD);
    w.set(x, y, z + 1, BlockType::WOOD);
}

void Environment::placeLamp(World& w, int x, int y, int z) {
    w.set(x, y, z, BlockType::LAMP);
}

// ── Library ─────────────────────────────────────────────────────────────────
//
//  22×18 room, stone outer walls, carpet floor, bookshelf inner walls,
//  9 individual reading desks in a 3×3 grid.
//
void Environment::buildLibrary(World& w) {
    // Outer stone shell
    placePerimeterWalls(w, 0, 0, 21, 17, 0, 4, BlockType::STONE);

    // Carpet floor (interior)
    for (int y = 1; y < 17; ++y)
        for (int x = 1; x < 21; ++x)
            w.set(x, y, 0, BlockType::CARPET);

    // Bookshelf walls along interior perimeter (z=1..3)
    for (int z = 1; z <= 3; ++z) {
        for (int x = 1; x <= 20; ++x) {
            w.set(x, 1, z, BlockType::BOOKSHELF);
            w.set(x, 16, z, BlockType::BOOKSHELF);
        }
        for (int y = 2; y <= 15; ++y) {
            w.set(1,  y, z, BlockType::BOOKSHELF);
            w.set(20, y, z, BlockType::BOOKSHELF);
        }
    }

    // Overhead lamps
    placeLamp(w,  5,  5, 4);
    placeLamp(w, 10,  5, 4);
    placeLamp(w, 15,  5, 4);
    placeLamp(w,  5, 10, 4);
    placeLamp(w, 10, 10, 4);
    placeLamp(w, 15, 10, 4);
    placeLamp(w,  5, 14, 4);
    placeLamp(w, 10, 14, 4);
    placeLamp(w, 15, 14, 4);

    // Corner plants
    w.set(2,  2, 1, BlockType::PLANT);
    w.set(19, 2, 1, BlockType::PLANT);
    w.set(2, 15, 1, BlockType::PLANT);
    w.set(19,15, 1, BlockType::PLANT);

    // Reading desks in 3×3 grid
    // Rows at y=3,7,11; Columns at x=3,7,11
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            placeDesk(w, 3 + col * 4, 3 + row * 4, 1);
}

// ── Classroom ───────────────────────────────────────────────────────────────
//
//  22×16 room, whiteboard on the west wall, 3×3 rows of desks facing it.
//
void Environment::buildClassroom(World& w) {
    placePerimeterWalls(w, 0, 0, 21, 15, 0, 4, BlockType::STONE);

    // Tile floor
    for (int y = 1; y < 15; ++y)
        for (int x = 1; x < 21; ++x)
            w.set(x, y, 0, BlockType::CARPET);

    // Whiteboard on left wall (x=1, y=3..12, z=1..3)
    for (int y = 3; y <= 12; ++y)
        for (int z = 1; z <= 3; ++z)
            w.set(1, y, z, BlockType::WHITEBOARD);

    // Teacher desk near board
    placeDesk(w, 3, 6, 1);

    // Student desks: 3 rows × 3 columns
    // Rows at y=4,7,10; Columns at x=6,10,14
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col) {
            int dx = 6  + col * 4;
            int dy = 4  + row * 3;
            placeDesk(w,  dx, dy, 1);
            placeChair(w, dx, dy + 2, 1);
        }

    // Lamps
    for (int lx : {6, 11, 16})
        for (int ly : {3, 8, 13})
            placeLamp(w, lx, ly, 4);

    // Notice board on right wall
    for (int y = 4; y <= 11; ++y)
        for (int z = 1; z <= 2; ++z)
            w.set(20, y, z, BlockType::CHALKBOARD);
}

// ── Round Table ─────────────────────────────────────────────────────────────
//
//  20×20 room with a circular arrangement of desks and a central table.
//
void Environment::buildRoundTable(World& w) {
    placePerimeterWalls(w, 0, 0, 19, 19, 0, 4, BlockType::STONE);

    // Carpet floor
    for (int y = 1; y < 19; ++y)
        for (int x = 1; x < 19; ++x)
            w.set(x, y, 0, BlockType::CARPET);

    // Central round-ish table (5×5 area of DESK surface)
    for (int y = 8; y <= 12; ++y)
        for (int x = 7; x <= 13; ++x) {
            w.set(x, y, 1, BlockType::WOOD);
            w.set(x, y, 2, BlockType::DESK);
        }

    // Corner chalkboards (discussion boards)
    for (int z = 1; z <= 3; ++z) {
        w.set(1,  1, z, BlockType::CHALKBOARD);
        w.set(1, 18, z, BlockType::CHALKBOARD);
        w.set(18, 1, z, BlockType::CHALKBOARD);
        w.set(18,18, z, BlockType::CHALKBOARD);
    }

    // 8 chairs around the table (approximate circle)
    struct Seat { int x, y; };
    Seat seats[] = {
        {9,  5}, {12,  5},  // North
        {14,  8}, {14, 12},  // East
        {12, 15}, {9,  15},  // South
        {5, 12}, {5,   8},  // West
    };
    for (auto& s : seats)
        placeChair(w, s.x, s.y, 1);

    // Lamps at cardinal positions (high up)
    placeLamp(w,  9,  2, 4);
    placeLamp(w, 17,  9, 4);
    placeLamp(w,  9, 17, 4);
    placeLamp(w,  2,  9, 4);

    // Corner plants
    w.set(2,  2, 1, BlockType::PLANT);
    w.set(17, 2, 1, BlockType::PLANT);
    w.set(2, 17, 1, BlockType::PLANT);
    w.set(17,17, 1, BlockType::PLANT);
}
