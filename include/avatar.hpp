#pragma once
#include "types.hpp"
#include "activity_monitor.hpp"
#include <string>
#include <memory>

// ---------------------------------------------------------------------------
// avatar.hpp — Per-user avatar: position, state machine, animation
//
// State machine:
//
//       any input
//  AFK ──────────► IDLE ──(score≥5)──► ACTIVE ──(score≥50)──► FOCUSED
//   ▲                                     │                       │
//   │         timeSinceLast ≥ 120s         │    score < 5 or       │
//   └─────────────────────────────────────┘    timeSinceLast≥30s  │
//                                         ◄───────────────────────┘
//
// ---------------------------------------------------------------------------

class Avatar {
public:
    struct Particle {
        Vec2f  pos;     // screen-space offset from avatar centre
        Vec2f  vel;
        float  life;    // seconds remaining
        float  maxLife;
        Color  color;
    };

    // id      — unique user identifier
    // name    — display name shown above avatar
    // gridPos — starting tile in the world grid (x, y)
    // isLocal — true for the player-controlled avatar
    Avatar(int id, const std::string& name, Vec3i gridPos, bool isLocal = false);

    // ── Per-frame update ────────────────────────────────────────────────────
    void update(float dt);

    // ── Input forwarding (only meaningful for local avatar) ─────────────────
    void onKeystroke();
    void onMouseMove();
    void onMouseClick();

    // ── Movement ────────────────────────────────────────────────────────────
    // Request movement to adjacent tile; returns false if blocked
    bool moveTo(int newX, int newY, int surfaceZ);

    // ── Getters ─────────────────────────────────────────────────────────────
    int              id()        const { return id_; }
    const std::string& name()   const { return name_; }
    AvatarState      state()    const { return state_; }
    Vec3i            gridPos()  const { return gridPos_; }
    Vec2f            smoothPos()const { return smoothPos_; }  // lerped
    bool             isLocal()  const { return isLocal_; }

    // Animation values for the renderer
    float bobOffset()    const { return bobOffset_; }    // pixels, vertical
    float glowIntensity()const { return glowIntensity_;}  // 0-1
    Color tintColor()   const;

    const std::vector<Particle>& particles() const { return particles_; }

    // Remote avatar: state pushed from network / server
    void setRemoteState(AvatarState s, Vec3i pos);

    // Stats
    float keystrokesPerMinute() const { return monitor_.keystrokesPerMinute(); }
    float focusStreak()         const { return focusStreak_; } // seconds in FOCUSED

private:
    int         id_;
    std::string name_;
    bool        isLocal_;

    Vec3i       gridPos_;
    Vec2f       smoothPos_;   // screen-grid coords, lerped toward gridPos_

    AvatarState        state_;
    ActivityMonitor    monitor_;

    // Animation
    float   animTime_;        // total elapsed time for trig functions
    float   bobOffset_;
    float   glowIntensity_;
    float   focusStreak_;     // cumulative FOCUSED seconds
    float   lerpSpeed_ = 8.f; // tiles/sec smoothing

    std::vector<Particle> particles_;

    void updateAnimation(float dt);
    void updateParticles(float dt);
    void spawnParticle();
    void transitionState(AvatarState newState);
};
