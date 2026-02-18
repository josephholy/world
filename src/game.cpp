#include "game.hpp"
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------------
// game.cpp
// ---------------------------------------------------------------------------

Game::Game() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
}

// ── Initialisation ───────────────────────────────────────────────────────────

bool Game::init() {
    if (!renderer_.init(Config::WINDOW_TITLE, Config::SCREEN_W, Config::SCREEN_H))
        return false;

    switchEnvironment(EnvironmentType::LIBRARY);
    spawnLocalAvatar();
    spawnRemoteAvatars(4);

    running_  = true;
    lastTick_ = SDL_GetPerformanceCounter();
    return true;
}

// ── Main loop ────────────────────────────────────────────────────────────────
//
//  Fixed-timestep update with variable rendering:
//    accumulator += realDelta
//    while accumulator >= FIXED_DT:
//        update(FIXED_DT)
//        accumulator -= FIXED_DT
//    render()
//
void Game::run() {
    while (running_) {
        uint64_t now  = SDL_GetPerformanceCounter();
        float realDt  = static_cast<float>(now - lastTick_) /
                        static_cast<float>(SDL_GetPerformanceFrequency());
        lastTick_ = now;
        realDt = std::min(realDt, 0.1f);  // clamp to avoid spiral of death

        fps_ = 1.f / std::max(realDt, 0.0001f);

        accumulator_ += realDt;
        while (accumulator_ >= Config::FIXED_DT) {
            handleEvents();
            update(Config::FIXED_DT);
            accumulator_ -= Config::FIXED_DT;
            elapsed_     += Config::FIXED_DT;
        }
        render();
    }
    renderer_.shutdown();
}

// ── Event handling ───────────────────────────────────────────────────────────

void Game::handleEvents() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_QUIT:
                running_ = false;
                break;

            case SDL_KEYDOWN:
                handleKeyDown(ev.key.keysym.sym);
                // Every key press is an activity event
                localAvatar_->onKeystroke();
                break;

            case SDL_KEYUP:
                handleKeyUp(ev.key.keysym.sym);
                break;

            case SDL_MOUSEMOTION:
                localAvatar_->onMouseMove();
                handleMouseMotion(ev.motion.xrel, ev.motion.yrel);
                break;

            case SDL_MOUSEBUTTONDOWN:
                localAvatar_->onMouseClick();
                handleMouseButton(ev.button.button);
                break;
        }
    }

    // Camera pan from held keys
    int panSpeed = 4;
    if (panKeys_[0]) renderer_.pan( 0,  panSpeed); // W → scroll up
    if (panKeys_[1]) renderer_.pan( panSpeed, 0);  // A → scroll left
    if (panKeys_[2]) renderer_.pan( 0, -panSpeed); // S → scroll down
    if (panKeys_[3]) renderer_.pan(-panSpeed, 0);  // D → scroll right
}

void Game::handleKeyDown(SDL_Keycode key) {
    switch (key) {
        // Avatar movement (arrow keys)
        case SDLK_UP:    moveAvatar( 0, -1); break;
        case SDLK_DOWN:  moveAvatar( 0,  1); break;
        case SDLK_LEFT:  moveAvatar(-1,  0); break;
        case SDLK_RIGHT: moveAvatar( 1,  0); break;

        // Camera pan (WASD)
        case SDLK_w: panKeys_[0] = true; break;
        case SDLK_a: panKeys_[1] = true; break;
        case SDLK_s: panKeys_[2] = true; break;
        case SDLK_d: panKeys_[3] = true; break;

        // Environment switching (number keys 1/2/3)
        case SDLK_1: switchEnvironment(EnvironmentType::LIBRARY);    break;
        case SDLK_2: switchEnvironment(EnvironmentType::CLASSROOM);  break;
        case SDLK_3: switchEnvironment(EnvironmentType::ROUND_TABLE);break;

        // Escape → quit
        case SDLK_ESCAPE: running_ = false; break;

        default: break;
    }
}

void Game::handleKeyUp(SDL_Keycode key) {
    switch (key) {
        case SDLK_w: panKeys_[0] = false; break;
        case SDLK_a: panKeys_[1] = false; break;
        case SDLK_s: panKeys_[2] = false; break;
        case SDLK_d: panKeys_[3] = false; break;
        default: break;
    }
}

void Game::handleMouseMotion(int dx, int dy) {
    (void)dx; (void)dy;
    // Mouse motion already recorded in handleEvents via onMouseMove()
}

void Game::handleMouseButton(Uint8 btn) {
    (void)btn;
    // Mouse click already recorded in handleEvents via onMouseClick()
}

// ── Avatar movement ──────────────────────────────────────────────────────────

void Game::moveAvatar(int dx, int dy) {
    if (!localAvatar_) return;
    Vec3i cur = localAvatar_->gridPos();
    int nx = cur.x + dx;
    int ny = cur.y + dy;

    if (!world_.isWalkable(nx, ny)) return;

    int nz = world_.surfaceZ(nx, ny);
    if (nz < 0) return;

    localAvatar_->moveTo(nx, ny, nz);
}

// ── Per-frame update ─────────────────────────────────────────────────────────

void Game::update(float dt) {
    if (localAvatar_) localAvatar_->update(dt);
    updateRemoteUsers(dt);
}

// ── Simulated remote users ────────────────────────────────────────────────────
//
//  Remote avatars cycle through realistic study patterns:
//    IDLE → ACTIVE (they start working)
//    ACTIVE → FOCUSED (they hit a flow state)
//    FOCUSED → IDLE (they take a break)
//    IDLE → AFK (they step away)
//    AFK → IDLE (they return)
//
void Game::updateRemoteUsers(float dt) {
    static const AvatarState CYCLE[] = {
        AvatarState::IDLE, AvatarState::ACTIVE,
        AvatarState::FOCUSED, AvatarState::ACTIVE,
        AvatarState::IDLE, AvatarState::AFK,
    };
    static const int CYCLE_LEN = 6;

    static int cycleIdx[8] = {};  // state index per remote user

    for (size_t i = 0; i < remoteUsers_.size(); ++i) {
        auto& ru = remoteUsers_[i];
        ru.avatar->update(dt);
        ru.nextStateChange -= dt;

        if (ru.nextStateChange <= 0.f) {
            cycleIdx[i] = (cycleIdx[i] + 1) % CYCLE_LEN;
            AvatarState nextState = CYCLE[cycleIdx[i]];
            ru.avatar->setRemoteState(nextState, ru.avatar->gridPos());

            // Hold each state for a randomised interval (5..30 seconds)
            ru.nextStateChange = 5.f + static_cast<float>(std::rand() % 25);
        }

        // Occasionally wander to an adjacent tile
        static float wanderTimer[8] = {};
        wanderTimer[i] += dt;
        if (wanderTimer[i] > 8.f + static_cast<float>(i * 3)) {
            wanderTimer[i] = 0.f;
            Vec3i pos = ru.avatar->gridPos();
            int dxr = (std::rand() % 3) - 1;
            int dyr = (std::rand() % 3) - 1;
            int nx = pos.x + dxr;
            int ny = pos.y + dyr;
            if (world_.isWalkable(nx, ny)) {
                int nz = world_.surfaceZ(nx, ny);
                ru.avatar->moveTo(nx, ny, nz);
            }
        }
    }
}

// ── Render ───────────────────────────────────────────────────────────────────

void Game::render() {
    renderer_.beginFrame();

    renderer_.drawWorld(world_);

    // Draw remote avatars first (behind local if on same tile)
    for (auto& ru : remoteUsers_)
        renderer_.drawAvatar(*ru.avatar);

    if (localAvatar_)
        renderer_.drawAvatar(*localAvatar_);

    // Collect pointers to remote avatars for HUD
    std::vector<const Avatar*> others;
    for (auto& ru : remoteUsers_)
        others.push_back(ru.avatar.get());

    if (localAvatar_)
        renderer_.drawHUD(*localAvatar_, others, envDef_.name, fps_);

    renderer_.endFrame();
}

// ── Environment switching ─────────────────────────────────────────────────────

void Game::switchEnvironment(EnvironmentType type) {
    currentEnv_ = type;
    world_      = Environment::build(type);
    envDef_     = Environment::metaFor(type);

    // Reposition local avatar at first spawn
    if (localAvatar_ && !envDef_.spawns.empty()) {
        auto& sp = envDef_.spawns[0];
        int sz   = world_.surfaceZ(sp.pos.x, sp.pos.y);
        localAvatar_->moveTo(sp.pos.x, sp.pos.y, std::max(0, sz));
    }

    // Reposition remote avatars at subsequent spawns
    for (size_t i = 0; i < remoteUsers_.size(); ++i) {
        size_t spIdx = (i + 1) % envDef_.spawns.size();
        auto&  sp    = envDef_.spawns[spIdx];
        int    sz    = world_.surfaceZ(sp.pos.x, sp.pos.y);
        remoteUsers_[i].avatar->moveTo(sp.pos.x, sp.pos.y, std::max(0, sz));
    }
}

// ── Avatar spawning ───────────────────────────────────────────────────────────

void Game::spawnLocalAvatar() {
    Vec3i startPos = {5, 5, 1};
    if (!envDef_.spawns.empty())
        startPos = envDef_.spawns[0].pos;

    localAvatar_ = std::make_unique<Avatar>(0, "You", startPos, /*isLocal=*/true);
}

void Game::spawnRemoteAvatars(int count) {
    static const char* NAMES[] = {
        "Alice", "Bob", "Carol", "Dave",
        "Eve",   "Frank", "Grace", "Hank"
    };

    remoteUsers_.clear();
    int nameCount = sizeof(NAMES) / sizeof(NAMES[0]);

    for (int i = 0; i < count; ++i) {
        size_t spIdx = (i + 1) % std::max(size_t(1), envDef_.spawns.size());
        Vec3i pos = (spIdx < envDef_.spawns.size())
                  ? envDef_.spawns[spIdx].pos
                  : Vec3i{4 + i * 2, 4, 1};

        std::string name = NAMES[i % nameCount];
        auto av = std::make_unique<Avatar>(i + 1, name, pos, false);
        // Stagger initial states for visual variety
        AvatarState initState = static_cast<AvatarState>(i % 4);
        av->setRemoteState(initState, pos);

        RemoteUser ru;
        ru.avatar            = std::move(av);
        ru.nextStateChange   = static_cast<float>(2 + i * 3);
        remoteUsers_.push_back(std::move(ru));
    }
}
