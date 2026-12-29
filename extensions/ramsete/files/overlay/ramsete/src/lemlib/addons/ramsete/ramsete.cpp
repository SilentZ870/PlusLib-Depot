// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/ramsete/api.hpp"
#include <algorithm>
#include <cmath>

namespace lemlib::addons::ramsete {

bool Tracker::start(Config config, std::uint32_t now, std::uint32_t timeout) {
    status = State::Invalid;
    if (!timeout || timeout > 0x7fffffffu || config.settleMs >= timeout) return false;
    for (float v : {config.trackWidth, config.wheelSpeed, config.b, config.zeta, config.positionTolerance,
                    config.headingTolerance})
        if (!std::isfinite(v) || v <= 0) return false;
    cfg = config;
    startMs = now;
    limit = timeout;
    settling = false;
    status = State::Running;
    return true;
}

void Tracker::cancel() {
    if (status == State::Running) status = State::Canceled;
}

Output Tracker::update(std::uint32_t now, Pose p, Reference ref, bool atEnd) {
    if (status != State::Running) return {status};
    if (now - startMs >= limit) return {status = State::TimedOut};
    for (float v : {p.x, p.y, p.heading, ref.x, ref.y, ref.heading, ref.velocity, ref.omega})
        if (!std::isfinite(v)) return {status = State::Invalid};
    constexpr float rad = 0.01745329252f;
    const float b = cfg.b * 0.0254f * 0.0254f;
    const float theta = p.heading * rad;
    const float dx = ref.x - p.x, dy = ref.y - p.y;
    const float along = dx * std::sin(theta) + dy * std::cos(theta);
    const float right = dx * std::cos(theta) - dy * std::sin(theta);
    const float err = std::remainder(ref.heading * rad - theta, 360 * rad);
    const float sinc = std::abs(err) < 1e-4f ? 1 : std::sin(err) / err;
    const float gain = 2 * cfg.zeta * std::sqrt(ref.omega * ref.omega + b * ref.velocity * ref.velocity);
    float v = ref.velocity * std::cos(err) + gain * along;
    float w = ref.omega + gain * err + b * ref.velocity * sinc * right;

    if (atEnd) {
        const bool arrived = std::hypot(dx, dy) <= cfg.positionTolerance && std::abs(err) <= cfg.headingTolerance * rad;
        if (arrived) {
            if (!settling) since = now;
            settling = true;
            if (now - since >= cfg.settleMs) status = State::Reached;
            return {status};
        }
        v = std::clamp(3 * along, -10.f, 10.f);
        w = std::clamp(4 * err, -2.f, 2.f);
    }
    settling = false;
    const float turn = w * cfg.trackWidth / 2;
    const float scale = std::max(1.f, (std::abs(v) + std::abs(turn)) / cfg.wheelSpeed);
    if (!std::isfinite(scale) || !std::isfinite(v) || !std::isfinite(w)) return {status = State::Invalid};
    return {status, (v + turn) / scale, (v - turn) / scale};
}

} // namespace lemlib::addons::ramsete
