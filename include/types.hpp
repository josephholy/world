#pragma once
#include <cstdint>
#include <string>

// ---------------------------------------------------------------------------
// types.hpp — Shared enums, constants, and POD structs
// ---------------------------------------------------------------------------

// ── World / Voxel ──────────────────────────────────────────────────────────

enum class BlockType : uint8_t {
    AIR        = 0,
    STONE      = 1,  // floor / walls
    WOOD       = 2,  // tables, chairs
    BOOKSHELF  = 3,  // library walls
    DESK       = 4,  // individual study desks
    WHITEBOARD = 5,  // classroom front wall
    CARPET     = 6,  // soft floor variant
    LAMP       = 7,  // lighting props
    PLANT      = 8,  // decorative
    CHALKBOARD = 9,  // round-table discussion board
};

// ── Environment Type ───────────────────────────────────────────────────────

enum class EnvironmentType {
    LIBRARY,        // quiet solo study — bookshelves, individual desks
    CLASSROOM,      // lecture mode   — rows of desks, whiteboard up front
    ROUND_TABLE,    // group mode     — circular table, discussion boards
};

// ── Avatar Activity / State ────────────────────────────────────────────────

enum class AvatarState {
    AFK,        // inactive >2 min   → avatar sits, semi-transparent
    IDLE,       // inactive <30 s    → avatar stands still, grey tint
    ACTIVE,     // input detected    → avatar bobs, normal color
    FOCUSED,    // sustained activity → avatar glows, particle aura
};

// ── Color (RGBA 0-255) ─────────────────────────────────────────────────────

struct Color {
    uint8_t r, g, b, a;
    constexpr Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
        : r(r), g(g), b(b), a(a) {}
};

// ── 3D integer position in the voxel grid ─────────────────────────────────

struct Vec3i {
    int x, y, z;
    Vec3i(int x = 0, int y = 0, int z = 0) : x(x), y(y), z(z) {}
    bool operator==(const Vec3i& o) const { return x==o.x && y==o.y && z==o.z; }
};

// ── 2D float position for smooth avatar movement ──────────────────────────

struct Vec2f {
    float x, y;
    Vec2f(float x = 0.f, float y = 0.f) : x(x), y(y) {}
};

// ── Screen coordinate (pixels) ────────────────────────────────────────────

struct ScreenPos {
    int x, y;
};

// ── Constants ──────────────────────────────────────────────────────────────

namespace Config {
    // Window
    constexpr int   SCREEN_W        = 1280;
    constexpr int   SCREEN_H        = 720;
    constexpr char  WINDOW_TITLE[]  = "StudyWorld";

    // Isometric tile dimensions (pixels)
    constexpr int   TILE_W          = 64;   // full width  of isometric tile
    constexpr int   TILE_H          = 32;   // full height of isometric tile
    constexpr int   TILE_DEPTH      = 16;   // visual thickness of a block

    // World grid
    constexpr int   WORLD_X         = 24;
    constexpr int   WORLD_Y         = 24;
    constexpr int   WORLD_Z         = 6;

    // Game loop
    constexpr int   TARGET_FPS      = 60;
    constexpr float FIXED_DT        = 1.f / TARGET_FPS;

    // Activity thresholds (events in rolling 30-second window)
    constexpr int   THRESHOLD_ACTIVE    = 5;
    constexpr int   THRESHOLD_FOCUSED   = 50;

    // State timeout (seconds)
    constexpr float TIMEOUT_AFK     = 120.f;   // 2 minutes → AFK
    constexpr float TIMEOUT_IDLE    =  30.f;   // 30 seconds → IDLE

    // Avatar animation
    constexpr float BOB_SPEED       = 3.f;    // radians/sec
    constexpr float BOB_AMPLITUDE   = 4.f;    // pixels
    constexpr float GLOW_PULSE_SPEED= 2.f;

    // Colors per block
    constexpr Color COLOR_STONE     = {120, 120, 120};
    constexpr Color COLOR_WOOD      = {160, 100,  60};
    constexpr Color COLOR_BOOKSHELF = { 80,  50,  30};
    constexpr Color COLOR_DESK      = {200, 160,  80};
    constexpr Color COLOR_WHITEBOARD= {240, 240, 240};
    constexpr Color COLOR_CARPET    = { 60,  90, 160};
    constexpr Color COLOR_LAMP      = {255, 230, 100};
    constexpr Color COLOR_PLANT     = { 40, 150,  60};
    constexpr Color COLOR_CHALKBOARD= { 40,  80,  60};

    // Avatar state colors
    constexpr Color AVATAR_AFK      = {150, 150, 150, 120};
    constexpr Color AVATAR_IDLE     = {180, 180, 200, 200};
    constexpr Color AVATAR_ACTIVE   = { 80, 160, 255, 255};
    constexpr Color AVATAR_FOCUSED  = {255, 200,  50, 255};
}
