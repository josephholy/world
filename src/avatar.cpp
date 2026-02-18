#include "avatar.hpp"
#include <cmath>
#include <cstdlib>
#include <algorithm>

// ---------------------------------------------------------------------------
// avatar.cpp
// ---------------------------------------------------------------------------

Avatar::Avatar(int id, const std::string& name, Vec3i gridPos, bool isLocal)
    : id_(id)
    , name_(name)
    , isLocal_(isLocal)
    , gridPos_(gridPos)
    , smoothPos_({static_cast<float>(gridPos.x), static_cast<float>(gridPos.y)})
    , state_(AvatarState::IDLE)
    , animTime_(0.f)
    , bobOffset_(0.f)
    , glowIntensity_(0.f)
    , focusStreak_(0.f)
{}

// ── Per-frame update ────────────────────────────────────────────────────────

void Avatar::update(float dt) {
    // Activity monitor advances
    monitor_.update(dt);

    // Resolve new state from monitor
    AvatarState desired = monitor_.resolveState();
    if (desired != state_) transitionState(desired);

    // Track focus streak
    if (state_ == AvatarState::FOCUSED) focusStreak_ += dt;
    else if (state_ == AvatarState::AFK) focusStreak_ = 0.f;

    animTime_ += dt;

    // Smooth position toward grid target
    float tx = static_cast<float>(gridPos_.x);
    float ty = static_cast<float>(gridPos_.y);
    smoothPos_.x += (tx - smoothPos_.x) * std::min(1.f, lerpSpeed_ * dt);
    smoothPos_.y += (ty - smoothPos_.y) * std::min(1.f, lerpSpeed_ * dt);

    updateAnimation(dt);
    updateParticles(dt);

    // Occasionally spawn particles in FOCUSED state
    if (state_ == AvatarState::FOCUSED) {
        static float spawnTimer = 0.f;
        spawnTimer += dt;
        if (spawnTimer > 0.12f) {
            spawnParticle();
            spawnTimer = 0.f;
        }
    }
}

// ── Input forwarding ────────────────────────────────────────────────────────

void Avatar::onKeystroke()  { monitor_.recordKeystroke(); }
void Avatar::onMouseMove()  { monitor_.recordMouseMove(); }
void Avatar::onMouseClick() { monitor_.recordMouseClick(); }

// ── Movement ────────────────────────────────────────────────────────────────

bool Avatar::moveTo(int nx, int ny, int nz) {
    gridPos_ = {nx, ny, nz};
    return true;
}

// ── State transitions ───────────────────────────────────────────────────────

void Avatar::transitionState(AvatarState newState) {
    state_ = newState;
    // Clear particles when falling below FOCUSED
    if (newState != AvatarState::FOCUSED) particles_.clear();
}

// ── Animation ───────────────────────────────────────────────────────────────

void Avatar::updateAnimation(float dt) {
    (void)dt;
    switch (state_) {
        case AvatarState::AFK:
            bobOffset_     = 0.f;
            glowIntensity_ = 0.f;
            break;

        case AvatarState::IDLE:
            // Slow breathing bob
            bobOffset_     = std::sin(animTime_ * 0.8f) * 1.5f;
            glowIntensity_ = 0.f;
            break;

        case AvatarState::ACTIVE:
            // Energetic up-down bob
            bobOffset_     = std::sin(animTime_ * Config::BOB_SPEED)
                             * Config::BOB_AMPLITUDE;
            glowIntensity_ = 0.3f;
            break;

        case AvatarState::FOCUSED:
            // Strong bob + pulsing glow
            bobOffset_     = std::sin(animTime_ * Config::BOB_SPEED * 1.3f)
                             * Config::BOB_AMPLITUDE * 1.5f;
            glowIntensity_ = 0.6f + 0.4f *
                             std::sin(animTime_ * Config::GLOW_PULSE_SPEED);
            break;
    }
}

void Avatar::updateParticles(float dt) {
    for (auto& p : particles_) {
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.life  -= dt;
        // Fade out
        float alpha = p.life / p.maxLife;
        p.color.a = static_cast<uint8_t>(255.f * alpha);
    }
    // Erase dead particles
    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(),
                       [](const Particle& p){ return p.life <= 0.f; }),
        particles_.end());
}

void Avatar::spawnParticle() {
    // Random direction upward
    float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.f;
    float speed = 20.f + static_cast<float>(std::rand() % 30);
    Particle p;
    p.pos   = {0.f, 0.f};
    p.vel   = {std::cos(angle) * speed, std::sin(angle) * speed - 40.f};
    p.life  = 0.6f + static_cast<float>(std::rand() % 40) / 100.f;
    p.maxLife = p.life;
    // Gold/yellow sparks for FOCUSED
    p.color = {255, 200 + static_cast<uint8_t>(std::rand() % 55),
                     static_cast<uint8_t>(std::rand() % 80), 255};
    particles_.push_back(p);
}

// ── Tint color for renderer ─────────────────────────────────────────────────

Color Avatar::tintColor() const {
    switch (state_) {
        case AvatarState::AFK:     return Config::AVATAR_AFK;
        case AvatarState::IDLE:    return Config::AVATAR_IDLE;
        case AvatarState::ACTIVE:  return Config::AVATAR_ACTIVE;
        case AvatarState::FOCUSED: return Config::AVATAR_FOCUSED;
    }
    return Config::AVATAR_IDLE;
}

// ── Remote state injection ──────────────────────────────────────────────────

void Avatar::setRemoteState(AvatarState s, Vec3i pos) {
    state_   = s;
    gridPos_ = pos;
}
