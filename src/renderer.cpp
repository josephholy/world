#include "renderer.hpp"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <stdexcept>

// ---------------------------------------------------------------------------
// renderer.cpp — Isometric voxel renderer using SDL2 primitives
// ---------------------------------------------------------------------------

// ── 5×7 bitmap font (digits, letters A-Z, space) ────────────────────────────
// Each char is 5 columns × 7 rows, bit-packed into uint8_t[7].
// Only a minimal set is encoded here for the HUD.
static const uint8_t FONT5X7[][7] = {
    // ' ' (32)
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    // placeholder glyphs (all chars mapped to a filled box if unknown)
};

// ── Construction / Destruction ───────────────────────────────────────────────

Renderer::Renderer()
    : screenW_(Config::SCREEN_W), screenH_(Config::SCREEN_H)
    , originX_(Config::SCREEN_W / 2), originY_(Config::SCREEN_H / 4)
{}

Renderer::~Renderer() { shutdown(); }

bool Renderer::init(const std::string& title, int w, int h) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return false;

    window_ = SDL_CreateWindow(title.c_str(),
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               w, h, SDL_WINDOW_SHOWN);
    if (!window_) return false;

    renderer_ = SDL_CreateRenderer(window_, -1,
                                   SDL_RENDERER_ACCELERATED |
                                   SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) return false;

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    screenW_ = w;
    screenH_ = h;
    return true;
}

void Renderer::shutdown() {
    if (renderer_) { SDL_DestroyRenderer(renderer_); renderer_ = nullptr; }
    if (window_)   { SDL_DestroyWindow(window_);     window_   = nullptr; }
    SDL_Quit();
}

// ── Frame ────────────────────────────────────────────────────────────────────

void Renderer::beginFrame() {
    SDL_SetRenderDrawColor(renderer_, 20, 20, 30, 255);
    SDL_RenderClear(renderer_);
}

void Renderer::endFrame() {
    SDL_RenderPresent(renderer_);
}

// ── Isometric projection ─────────────────────────────────────────────────────

ScreenPos Renderer::isoProject(float gx, float gy, float gz) const {
    int sx = static_cast<int>(
        (gx - gy) * (Config::TILE_W / 2.f) + originX_);
    int sy = static_cast<int>(
        (gx + gy) * (Config::TILE_H / 2.f) - gz * Config::TILE_DEPTH + originY_);
    return {sx, sy};
}

// ── Color helpers ─────────────────────────────────────────────────────────────

void Renderer::setColor(Color c) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
}

Color Renderer::darken(Color c, float f) {
    return {
        static_cast<uint8_t>(c.r * f),
        static_cast<uint8_t>(c.g * f),
        static_cast<uint8_t>(c.b * f),
        c.a
    };
}

Color Renderer::blend(Color a, Color b, float t) {
    return {
        static_cast<uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t),
        static_cast<uint8_t>(a.a + (b.a - a.a) * t),
    };
}

Color Renderer::blockColor(BlockType bt) {
    switch (bt) {
        case BlockType::STONE:      return Config::COLOR_STONE;
        case BlockType::WOOD:       return Config::COLOR_WOOD;
        case BlockType::BOOKSHELF:  return Config::COLOR_BOOKSHELF;
        case BlockType::DESK:       return Config::COLOR_DESK;
        case BlockType::WHITEBOARD: return Config::COLOR_WHITEBOARD;
        case BlockType::CARPET:     return Config::COLOR_CARPET;
        case BlockType::LAMP:       return Config::COLOR_LAMP;
        case BlockType::PLANT:      return Config::COLOR_PLANT;
        case BlockType::CHALKBOARD: return Config::COLOR_CHALKBOARD;
        default:                    return {0,0,0,0};
    }
}

// ── Polygon fill (scanline) ───────────────────────────────────────────────────

void Renderer::fillPolygon(const SDL_Point* pts, int n, Color c) {
    if (n < 3) return;
    setColor(c);

    int minY = pts[0].y, maxY = pts[0].y;
    for (int i = 1; i < n; ++i) {
        minY = std::min(minY, pts[i].y);
        maxY = std::max(maxY, pts[i].y);
    }

    for (int y = minY; y <= maxY; ++y) {
        std::vector<int> xs;
        for (int i = 0; i < n; ++i) {
            int j = (i + 1) % n;
            int y0 = pts[i].y, y1 = pts[j].y;
            int x0 = pts[i].x, x1 = pts[j].x;
            if ((y0 <= y && y < y1) || (y1 <= y && y < y0)) {
                int x = x0 + (x1 - x0) * (y - y0) / (y1 - y0);
                xs.push_back(x);
            }
        }
        std::sort(xs.begin(), xs.end());
        for (size_t i = 0; i + 1 < xs.size(); i += 2)
            SDL_RenderDrawLine(renderer_, xs[i], y, xs[i+1], y);
    }
}

void Renderer::drawDiamond(int cx, int cy, int hw, int hh, Color c) {
    SDL_Point pts[4] = {
        {cx,      cy - hh},   // top
        {cx + hw, cy      },   // right
        {cx,      cy + hh},   // bottom
        {cx - hw, cy      },   // left
    };
    fillPolygon(pts, 4, c);
}

void Renderer::drawParallelogram(SDL_Point pts[4], Color c) {
    fillPolygon(pts, 4, c);
}

// ── Block drawing ─────────────────────────────────────────────────────────────
//
//  Each block occupies one isometric tile.
//  We draw three visible faces: top, left (south-west), right (south-east).
//
//  For tile at screen position (sx, sy) — the top centre of the tile:
//
//    Top face:    diamond centred at (sx, sy)
//    Left face:   parallelogram below-left
//    Right face:  parallelogram below-right

void Renderer::drawBlockTop(int sx, int sy, Color c) {
    int hw = Config::TILE_W / 2;
    int hh = Config::TILE_H / 2;
    drawDiamond(sx, sy, hw, hh, c);
}

void Renderer::drawBlockLeft(int sx, int sy, Color c) {
    int hw = Config::TILE_W / 2;
    int hh = Config::TILE_H / 2;
    int d  = Config::TILE_DEPTH;
    SDL_Point pts[4] = {
        {sx - hw, sy      },
        {sx,      sy + hh },
        {sx,      sy + hh + d},
        {sx - hw, sy + d  },
    };
    drawParallelogram(pts, c);
}

void Renderer::drawBlockRight(int sx, int sy, Color c) {
    int hw = Config::TILE_W / 2;
    int hh = Config::TILE_H / 2;
    int d  = Config::TILE_DEPTH;
    SDL_Point pts[4] = {
        {sx,      sy + hh },
        {sx + hw, sy      },
        {sx + hw, sy + d  },
        {sx,      sy + hh + d},
    };
    drawParallelogram(pts, c);
}

void Renderer::drawBlock(int sx, int sy, BlockType bt) {
    if (bt == BlockType::AIR) return;
    Color base  = blockColor(bt);
    Color left  = darken(base, 0.65f);
    Color right = darken(base, 0.80f);

    drawBlockLeft (sx, sy, left);
    drawBlockRight(sx, sy, right);
    drawBlockTop  (sx, sy, base);
}

// ── World rendering (painter's algorithm) ─────────────────────────────────────

void Renderer::drawWorld(const World& world) {
    // Iterate in painter's order: back-left to front-right, bottom to top
    for (int z = 0; z < Config::WORLD_Z; ++z)
        for (int y = 0; y < Config::WORLD_Y; ++y)
            for (int x = 0; x < Config::WORLD_X; ++x) {
                BlockType bt = world.get(x, y, z);
                if (bt == BlockType::AIR) continue;
                auto [sx, sy] = isoProject(
                    static_cast<float>(x),
                    static_cast<float>(y),
                    static_cast<float>(z));
                drawBlock(sx, sy, bt);
            }
}

// ── Avatar rendering ─────────────────────────────────────────────────────────

void Renderer::drawGlowRing(int sx, int sy, float intensity, Color c) {
    if (intensity <= 0.f) return;
    uint8_t alpha = static_cast<uint8_t>(intensity * 120.f);
    int radius = Config::TILE_W / 2 + 4;
    for (int r = radius; r <= radius + 4; ++r) {
        setColor({c.r, c.g, c.b, alpha});
        // Draw circle using SDL lines (approximate)
        for (int angle = 0; angle < 360; angle += 5) {
            float rad = angle * 3.14159f / 180.f;
            int px = sx + static_cast<int>(std::cos(rad) * r);
            int py = sy + static_cast<int>(std::sin(rad) * r * 0.5f);
            SDL_RenderDrawPoint(renderer_, px, py);
        }
    }
}

void Renderer::drawParticles(int sx, int sy, const Avatar& av) {
    for (const auto& p : av.particles()) {
        int px = sx + static_cast<int>(p.pos.x);
        int py = sy + static_cast<int>(p.pos.y);
        setColor(p.color);
        SDL_Rect r = {px - 2, py - 2, 4, 4};
        SDL_RenderFillRect(renderer_, &r);
    }
}

void Renderer::drawNameTag(int sx, int sy, const std::string& name, Color c) {
    // Simple colored bar above avatar
    int w  = static_cast<int>(name.size()) * 6 + 4;
    int tx = sx - w / 2;
    int ty = sy - 36;
    setColor({0, 0, 0, 160});
    SDL_Rect bg = {tx - 1, ty - 1, w + 2, 10};
    SDL_RenderFillRect(renderer_, &bg);
    setColor(c);
    SDL_Rect bar = {tx, ty, w, 8};
    SDL_RenderFillRect(renderer_, &bar);
    // Draw name letters as small blocks (simple pixel font replacement)
    setColor({0, 0, 0, 255});
    for (int i = 0; i < static_cast<int>(name.size()); ++i) {
        SDL_Rect dot = {tx + 2 + i * 6, ty + 2, 4, 4};
        SDL_RenderFillRect(renderer_, &dot);
    }
}

void Renderer::drawAvatarBody(int sx, int sy, const Avatar& av) {
    Color c = av.tintColor();
    int   bob = static_cast<int>(av.bobOffset());

    // Shadow / base tile tint
    drawDiamond(sx, sy, Config::TILE_W / 2 - 4, Config::TILE_H / 2 - 2,
                {0, 0, 0, 60});

    // Legs (2 rectangles)
    setColor(darken(c, 0.7f));
    SDL_Rect legL = {sx - 8, sy - 14 + bob, 6, 12};
    SDL_Rect legR = {sx + 2,  sy - 14 + bob, 6, 12};
    SDL_RenderFillRect(renderer_, &legL);
    SDL_RenderFillRect(renderer_, &legR);

    // Body
    setColor(c);
    SDL_Rect body = {sx - 9, sy - 26 + bob, 18, 14};
    SDL_RenderFillRect(renderer_, &body);

    // Head
    setColor(blend(c, {255, 220, 180, 255}, 0.5f));
    SDL_Rect head = {sx - 7, sy - 38 + bob, 14, 12};
    SDL_RenderFillRect(renderer_, &head);

    // Eyes (tiny dark squares, always visible)
    setColor({10, 10, 10, 255});
    SDL_Rect eyeL = {sx - 5, sy - 35 + bob, 3, 3};
    SDL_Rect eyeR = {sx + 2,  sy - 35 + bob, 3, 3};
    SDL_RenderFillRect(renderer_, &eyeL);
    SDL_RenderFillRect(renderer_, &eyeR);

    // AFK: avatar sitting (compress legs)
    if (av.state() == AvatarState::AFK) {
        setColor({80, 80, 80, 100});
        SDL_Rect sit = {sx - 10, sy - 10, 20, 8};
        SDL_RenderFillRect(renderer_, &sit);
    }
}

void Renderer::drawAvatar(const Avatar& av) {
    Vec2f sp = av.smoothPos();
    auto [sx, sy] = isoProject(sp.x, sp.y,
        static_cast<float>(av.gridPos().z + 1));

    // Glow ring (below body so it looks like floor glow)
    drawGlowRing(sx, sy + 4, av.glowIntensity(), av.tintColor());

    // Particles (behind body)
    drawParticles(sx, sy, av);

    // Main body
    drawAvatarBody(sx, sy, av);

    // Name tag
    drawNameTag(sx, sy, av.name(), av.tintColor());
}

// ── HUD ──────────────────────────────────────────────────────────────────────

void Renderer::drawHUD(const Avatar& local,
                       const std::vector<const Avatar*>& others,
                       const std::string& envName,
                       float fps) {
    // Top-left panel: environment name + FPS
    setColor({0, 0, 0, 160});
    SDL_Rect topPanel = {8, 8, 300, 60};
    SDL_RenderFillRect(renderer_, &topPanel);

    setColor({200, 200, 200, 255});
    SDL_Rect envBar  = {12, 12, 200, 8};
    SDL_RenderFillRect(renderer_, &envBar);

    // Local user stats panel (bottom-left)
    setColor({0, 0, 0, 170});
    SDL_Rect statsPanel = {8, screenH_ - 140, 260, 128};
    SDL_RenderFillRect(renderer_, &statsPanel);

    int sc = 0;
    Color stateColor = local.tintColor();

    // State indicator bar
    setColor(stateColor);
    SDL_Rect stateBar = {12, screenH_ - 136, 240, 12};
    SDL_RenderFillRect(renderer_, &stateBar);

    // Activity score bar (green fill)
    // We don't have direct access to score here — use glow as proxy
    float glowProxy = local.glowIntensity();
    setColor({40, 40, 40, 200});
    SDL_Rect scoreBg = {12, screenH_ - 118, 240, 10};
    SDL_RenderFillRect(renderer_, &scoreBg);
    setColor({60, 200, 80, 220});
    int scoreW = static_cast<int>(std::min(1.f, glowProxy) * 240.f);
    SDL_Rect scoreFg = {12, screenH_ - 118, scoreW, 10};
    SDL_RenderFillRect(renderer_, &scoreFg);

    // Focus streak bar (gold)
    float streakFrac = std::min(1.f, local.focusStreak() / 600.f); // 10 min cap
    setColor({40, 40, 40, 200});
    SDL_Rect streakBg = {12, screenH_ - 104, 240, 10};
    SDL_RenderFillRect(renderer_, &streakBg);
    setColor({255, 180, 30, 220});
    int streakW = static_cast<int>(streakFrac * 240.f);
    SDL_Rect streakFg = {12, screenH_ - 104, streakW, 10};
    SDL_RenderFillRect(renderer_, &streakFg);

    // Online users panel (top-right)
    int panelX = screenW_ - 170;
    setColor({0, 0, 0, 160});
    int usersH = static_cast<int>(24 + (1 + others.size()) * 20);
    SDL_Rect usersPanel = {panelX, 8, 160, usersH};
    SDL_RenderFillRect(renderer_, &usersPanel);

    // Local user indicator
    Color lc = local.tintColor();
    setColor(lc);
    SDL_Rect localDot = {panelX + 8, 14, 10, 10};
    SDL_RenderFillRect(renderer_, &localDot);

    // Other users
    for (size_t i = 0; i < others.size(); ++i) {
        Color rc = others[i]->tintColor();
        setColor(rc);
        SDL_Rect dot = {panelX + 8, static_cast<int>(34 + i * 20), 10, 10};
        SDL_RenderFillRect(renderer_, &dot);
    }

    // Controls reminder (bottom-right)
    setColor({0, 0, 0, 140});
    SDL_Rect ctrlPanel = {screenW_ - 200, screenH_ - 100, 192, 92};
    SDL_RenderFillRect(renderer_, &ctrlPanel);
    setColor({120, 120, 120, 255});
    int lineY = screenH_ - 96;
    for (int line = 0; line < 4; ++line) {
        SDL_Rect lineBar = {screenW_ - 196, lineY + line * 22, 160, 4};
        SDL_RenderFillRect(renderer_, &lineBar);
    }
}
