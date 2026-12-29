// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/stall-recovery/api.hpp"
#include <algorithm>
#include <cmath>

namespace lemlib::addons::stall_recovery {

bool Guard::start(std::uint32_t now, std::uint32_t timeout, Policy p) {
    state = Action::Invalid;
    if (!timeout || timeout > 0x7fffffffu || p.windowMs < 50 || p.windowMs > 60000 || p.retryPauseMs > 5000 ||
        !(p.minCommand > 0 && p.minCommand <= 127) || !(p.minTravel > 0 && p.minTravel < 100) ||
        !(p.minTurnDeg > 0 && p.minTurnDeg <= 360))
        return false;
    policy = p;
    begin = now;
    limit = timeout;
    retries = lost = 0;
    watching = false;
    state = Action::Drive;
    return true;
}

void Guard::cancel() {
    if (state == Action::Drive || state == Action::Pause) state = Action::Canceled;
}

Decision Guard::update(std::uint32_t now, float travel, float turn, float l, float r) {
    auto stop = [&](Action a) {
        state = a;
        return Decision {a, 0, 0, 0, retries};
    };
    if (state != Action::Drive && state != Action::Pause) return stop(state);
    if (now - begin >= limit) return stop(Action::TimedOut);
    if (!std::isfinite(travel) || !std::isfinite(turn) || !(std::abs(l) <= 127) || !(std::abs(r) <= 127))
        return stop(Action::Invalid);
    if (state == Action::Pause) {
        if (now - pause < policy.retryPauseMs) return {state, 0, 0, anchor - begin, retries};
        // One stopped cycle lets the caller resample the reference before restarting.
        lost = now - anchor;
        state = Action::Drive;
        watching = false;
        return {Action::Retry, 0, 0, anchor - begin, retries};
    }
    if (std::max(std::abs(l), std::abs(r)) < policy.minCommand) watching = false;
    else if (!watching || std::abs(travel - startDistance) >= policy.minTravel ||
             std::abs(turn - startTurn) >= policy.minTurnDeg) {
        anchor = now;
        startDistance = travel;
        startTurn = turn;
        watching = true;
    } else if (now - anchor >= policy.windowMs) {
        if (retries || !policy.retryPauseMs) return stop(Action::Stalled);
        pause = now;
        state = Action::Pause;
        ++retries;
        return {state, 0, 0, anchor - begin, retries};
    }
    return {state, l, r, now - begin - lost, retries};
}

} // namespace lemlib::addons::stall_recovery
