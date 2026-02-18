#pragma once
#include "types.hpp"
#include "world.hpp"
#include "avatar.hpp"
#include "environment.hpp"
#include "renderer.hpp"
#include <SDL2/SDL.h>
#include <vector>
#include <memory>
#include <string>

// ---------------------------------------------------------------------------
// game.hpp — Top-level game controller
//
// Responsibilities:
//  • SDL event loop
//  • Fixed-timestep physics/logic update
//  • Environment switching (Library / Classroom / Round Table)
//  • Input routing → local avatar activity monitor + movement
//  • Simulated remote avatars (demonstrating multi-user dynamics)
//  • Orchestrates renderer draw calls each frame
// ---------------------------------------------------------------------------

class Game {
public:
    Game();
    ~Game() = default;

    bool init();
    void run();
    void quit() { running_ = false; }

private:
    // ── State ────────────────────────────────────────────────────────────────
    bool running_ = false;

    World             world_;
    EnvironmentType   currentEnv_ = EnvironmentType::LIBRARY;
    EnvironmentDef    envDef_;

    std::unique_ptr<Avatar> localAvatar_;

    // Simulated remote users for demo purposes
    // In a real networked game, these would be updated from the server.
    struct RemoteUser {
        std::unique_ptr<Avatar> avatar;
        float   nextStateChange = 0.f;  // seconds until next simulated event
        AvatarState targetState = AvatarState::ACTIVE;
    };
    std::vector<RemoteUser> remoteUsers_;

    Renderer renderer_;

    // ── Timing ───────────────────────────────────────────────────────────────
    uint64_t lastTick_    = 0;
    float    accumulator_ = 0.f;
    float    elapsed_     = 0.f;   // total game time (seconds)
    float    fps_         = 0.f;

    // ── Camera pan ───────────────────────────────────────────────────────────
    bool  panKeys_[4] = {false,false,false,false}; // W A S D

    // ── Methods ──────────────────────────────────────────────────────────────
    void handleEvents();
    void update(float dt);
    void render();

    // Environment management
    void switchEnvironment(EnvironmentType type);
    void spawnLocalAvatar();
    void spawnRemoteAvatars(int count = 4);

    // Input handling
    void handleKeyDown(SDL_Keycode key);
    void handleKeyUp  (SDL_Keycode key);
    void handleMouseMotion(int dx, int dy);
    void handleMouseButton(Uint8 btn);

    // Local avatar movement (WASD + arrow keys → grid movement)
    void moveAvatar(int dx, int dy);

    // Simulated remote user behaviour
    void updateRemoteUsers(float dt);
};
