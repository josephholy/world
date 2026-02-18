#include "activity_monitor.hpp"
#include <numeric>
#include <algorithm>

// ---------------------------------------------------------------------------
// activity_monitor.cpp
// ---------------------------------------------------------------------------

ActivityMonitor::ActivityMonitor(float windowSeconds)
    : windowSecs_(windowSeconds)
    , elapsed_(0.f)
    , timeSinceLast_(9999.f)
{}

void ActivityMonitor::update(float dt) {
    elapsed_       += dt;
    timeSinceLast_ += dt;
    purgeOld();
}

void ActivityMonitor::purgeOld() {
    float cutoff = elapsed_ - windowSecs_;
    while (!events_.empty() && events_.front().timestamp < cutoff)
        events_.pop_front();
}

void ActivityMonitor::push(int weight) {
    events_.push_back({elapsed_, weight});
    timeSinceLast_ = 0.f;
}

void ActivityMonitor::recordKeystroke()  { push(1); }
void ActivityMonitor::recordMouseMove()  { push(1); }
void ActivityMonitor::recordMouseClick() { push(2); }

int ActivityMonitor::score() const {
    int total = 0;
    for (const auto& e : events_) total += e.weight;
    return total;
}

float ActivityMonitor::keystrokesPerMinute() const {
    // Count only keystroke-weight events (weight == 1 from keystrokes)
    int ks = 0;
    for (const auto& e : events_)
        if (e.weight == 1) ++ks;
    // Scale to per-minute from the rolling window
    return (windowSecs_ > 0.f)
        ? static_cast<float>(ks) / windowSecs_ * 60.f
        : 0.f;
}

AvatarState ActivityMonitor::resolveState() const {
    float tsl = timeSinceLast_;
    int   s   = score();

    if (tsl >= Config::TIMEOUT_AFK)
        return AvatarState::AFK;

    if (tsl >= Config::TIMEOUT_IDLE || s < Config::THRESHOLD_ACTIVE)
        return AvatarState::IDLE;

    if (s >= Config::THRESHOLD_FOCUSED)
        return AvatarState::FOCUSED;

    return AvatarState::ACTIVE;
}
