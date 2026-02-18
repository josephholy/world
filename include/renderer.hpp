#pragma once
#include "types.hpp"
#include "world.hpp"
#include "avatar.hpp"
#include <SDL2/SDL.h>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// renderer.hpp — Isometric SDL2 renderer
//
// Isometric projection (2:1 diamond tiles):
//
//   screen_x = (gx - gy) * (TILE_W / 2) + originX
//   screen_y = (gx + gy) * (TILE_H / 2) - gz * TILE_DEPTH + originY
//
// Blocks are drawn back-to-front (painter's algorithm) so near blocks
// correctly occlude far ones.
// ---------------------------------------------------------------------------

class Renderer {
public:
    Renderer();
    ~Renderer();

    // Returns false if SDL initialisation fails
    bool init(const std::string& title, int w, int h);
    void shutdown();

    // ── Scene ───────────────────────────────────────────────────────────────
    void beginFrame();
    void endFrame();

    // Draw the full voxel world
    void drawWorld(const World& world);

    // Draw a single avatar
    void drawAvatar(const Avatar& avatar);

    // Draw HUD (activity stats, environment name, etc.)
    void drawHUD(const Avatar& local,
                 const std::vector<const Avatar*>& others,
                 const std::string& envName,
                 float fps);

    // ── Camera ──────────────────────────────────────────────────────────────
    void setOrigin(int x, int y) { originX_ = x; originY_ = y; }
    void pan(int dx, int dy)     { originX_ += dx; originY_ += dy; }

    SDL_Renderer* sdlRenderer() { return renderer_; }

private:
    SDL_Window*   window_   = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    int screenW_, screenH_;
    int originX_, originY_;   // isometric world origin on screen

    // ── Isometric helpers ────────────────────────────────────────────────────
    ScreenPos isoProject(float gx, float gy, float gz) const;

    // Draw one block face (top, left, right)
    void drawBlockTop  (int sx, int sy, Color c);
    void drawBlockLeft (int sx, int sy, Color c);
    void drawBlockRight(int sx, int sy, Color c);
    void drawBlock     (int sx, int sy, BlockType bt);

    // Draw a filled diamond (top face of isometric tile)
    void drawDiamond(int cx, int cy, int hw, int hh, Color c);
    // Draw a filled parallelogram (left or right face)
    void drawParallelogram(SDL_Point pts[4], Color c);

    // Avatar body drawn as a colored pillar above its tile
    void drawAvatarBody(int sx, int sy, const Avatar& av);
    void drawGlowRing  (int sx, int sy, float intensity, Color c);
    void drawParticles (int sx, int sy, const Avatar& av);
    void drawNameTag   (int sx, int sy, const std::string& name, Color c);

    // SDL fill polygon helper using scanline
    void fillPolygon(const SDL_Point* pts, int n, Color c);

    // Set draw color with alpha
    void setColor(Color c);

    // Simple text rendering (colored rectangles as pixel "font" placeholder)
    void drawText(int x, int y, const std::string& text, Color c, int scale = 1);
    void drawChar(int x, int y, char ch, Color c, int scale);

    static Color darken(Color c, float f);
    static Color blend (Color a, Color b, float t);

    // Block color lookup
    static Color blockColor(BlockType bt);
};
