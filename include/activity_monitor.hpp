#pragma once
#include "types.hpp"
#include <deque>

// ---------------------------------------------------------------------------
// activity_monitor.hpp
//
// Tracks user input events in a rolling 30-second window and produces an
// activity score used to drive avatar state transitions.
//
// Score semantics:
//   [0,  5)  → IDLE / AFK depending on time-since-last-event
//   [5, 50)  → ACTIVE
//   [50, ∞)  → FOCUSED
// ---------------------------------------------------------------------------

class ActivityMonitor {
public:
    explicit ActivityMonitor(float windowSeconds = 30.f);

    // Called every frame with elapsed time (seconds)
    void update(float dt);

    // Call these from the event loop
    void recordKeystroke();
    void recordMouseMove();
    void recordMouseClick();

    // Derived metrics
    int         score()          const;   // events in current window
    float       timeSinceLast()  const { return timeSinceLast_; }
    AvatarState resolveState()   const;

    // Keystrokes per minute (typing speed approximation)
    float keystrokesPerMinute() const;

private:
    struct Event {
        float timestamp;   // seconds since monitor creation
        int   weight;      // keystrokes = 1, mouse = 1, click = 2
    };

    float            windowSecs_;
    float            elapsed_;         // total time since creation
    float            timeSinceLast_;   // seconds since last event
    std::deque<Event> events_;

    void purgeOld();
    void push(int weight);
};
