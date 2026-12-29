// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/motion-profile/api.hpp"
#include <algorithm>
#include <cmath>

namespace lemlib::addons::motion_profile {
namespace {
constexpr float rad = 0.01745329252f;

bool positive(float x) { return std::isfinite(x) && x > 0; }

bool valid(WheelGains g) {
    return positive(g.kV) && std::isfinite(g.kS) && g.kS >= 0 && g.kS < 127 && std::isfinite(g.kA) && g.kA >= 0 &&
           std::isfinite(g.kP) && g.kP >= 0;
}

float effort(WheelGains g, float v, float acceleration, float measured) {
    const float friction = std::abs(v) < 0.01f ? 0 : std::copysign(g.kS, v);
    return friction + g.kV * v + g.kA * acceleration + g.kP * (v - measured);
}

float separation(const TrajectorySample& a, const TrajectorySample& b) { return std::hypot(a.x - b.x, a.y - b.y); }
} // namespace

Trajectory Trajectory::plan(const std::vector<Knot>& knots, float trackWidth, ProfileLimits limits) {
    if (knots.size() < 2 || knots.size() > 256 || !positive(trackWidth) || !positive(limits.acceleration) ||
        !positive(limits.braking) || !positive(limits.speed) || !positive(limits.wheelSpeed) ||
        !positive(limits.lateralAcceleration))
        return {};
    Trajectory result;
    result.track = trackWidth;
    result.wheel = limits.wheelSpeed;
    auto& nodes = result.points;
    const float direction = limits.reverse ? -1 : 1;
    // Cubic Hermite with analytic tangents. Store unsigned speeds and curvature until timing is known.
    for (size_t j = 1; j < knots.size(); ++j) {
        const auto& a = knots[j - 1];
        const auto& b = knots[j];
        const float dx = b.x - a.x, dy = b.y - a.y, length = std::hypot(dx, dy);
        if (!(length >= 0.01f && length <= 2048) || !std::isfinite(a.theta) || !std::isfinite(b.theta)) return {};
        const float h0 = std::remainder(a.theta, 360.f) * rad, h1 = std::remainder(b.theta, 360.f) * rad;
        const float ax = direction * length * std::sin(h0), ay = direction * length * std::cos(h0);
        const float bx = direction * length * std::sin(h1), by = direction * length * std::cos(h1);
        const int n = std::max(8, int(std::ceil(length * 3)));
        if (nodes.size() + n + 1 > 4096) return {};
        for (int i = 0; i <= n; ++i) {
            const float u = float(i) / n;
            auto axis = [&](float delta, float m0, float m1) {
                const float p = m0 + m1 - 2 * delta, q = 3 * delta - 2 * m0 - m1;
                return std::array<float, 3> {((p * u + q) * u + m0) * u, (3 * p * u + 2 * q) * u + m0,
                                             6 * p * u + 2 * q};
            };
            const auto X = axis(dx, ax, bx), Y = axis(dy, ay, by);
            const float rate = std::hypot(X[1], Y[1]);
            if (rate < 0.01f * length) return {}; // cusp
            const float curvature = (Y[1] * X[2] - X[1] * Y[2]) / (rate * rate * rate);
            const float bend = std::abs(curvature);
            const float cap = std::min({limits.speed, limits.wheelSpeed / (1 + bend * trackWidth / 2),
                                        std::sqrt(limits.lateralAcceleration / std::max(1e-8f, bend))});
            if (!positive(cap)) return {};
            if (i == 0 && !nodes.empty()) {
                nodes.back().velocity = std::min(nodes.back().velocity, cap);
                nodes.back().omega = (nodes.back().omega + curvature) / 2;
                continue;
            }
            float heading = std::atan2(direction * X[1], direction * Y[1]) / rad;
            if (!nodes.empty()) {
                const float change = std::remainder(heading - nodes.back().heading, 360.f);
                if (std::abs(change) > 45) return {};
                heading = nodes.back().heading + change;
            }
            nodes.push_back({0, i == n ? b.x : a.x + X[0], i == n ? b.y : a.y + Y[0], heading, cap, curvature});
        }
    }
    nodes.front().velocity = nodes.back().velocity = 0;
    auto limit = [](TrajectorySample& to, const TrajectorySample& from, float accel) {
        to.velocity =
            std::min(to.velocity, std::sqrt(from.velocity * from.velocity + 2 * accel * separation(to, from)));
    };
    for (size_t i = 1; i < nodes.size(); ++i) limit(nodes[i], nodes[i - 1], limits.acceleration);
    for (size_t i = nodes.size() - 1; i > 0; --i) limit(nodes[i - 1], nodes[i], limits.braking);
    for (size_t i = 0; i < nodes.size(); ++i) {
        auto& node = nodes[i];
        if (i) {
            const auto& prev = nodes[i - 1];
            node.time = prev.time + 2 * separation(node, prev) / (node.velocity + std::abs(prev.velocity));
            if (!std::isfinite(node.time) || node.time <= prev.time) return {};
        }
        node.omega *= node.velocity;
        node.velocity *= direction;
    }
    return result;
}

TrajectorySample Trajectory::sample(float t) const {
    if (points.empty() || !std::isfinite(t)) return {};
    if (t <= 0) return points.front();
    if (t >= duration()) return points.back();
    const auto hi =
        std::lower_bound(points.begin(), points.end(), t, [](const auto& p, float value) { return p.time < value; });
    const auto& a = *(hi - 1);
    const auto& b = *hi;
    const float u = (t - a.time) / (b.time - a.time);
    const float v = std::lerp(a.velocity, b.velocity, u);
    const float fraction = u * (a.velocity + v) / (a.velocity + b.velocity);
    return {t, std::lerp(a.x, b.x, fraction), std::lerp(a.y, b.y, fraction), std::lerp(a.heading, b.heading, fraction),
            v, std::lerp(a.omega, b.omega, u)};
}

Drive commands(float l, float r, float al, float ar, float ml, float mr, WheelGains left, WheelGains right, float cap) {
    if (!valid(left) || !valid(right) || !(cap > 0 && cap <= 127)) return {};
    const float a = effort(left, l, al, ml), b = effort(right, r, ar, mr);
    if (!std::isfinite(a) || !std::isfinite(b)) return {};
    const float scale = std::max(1.f, std::max(std::abs(a), std::abs(b)) / cap);
    return {a / scale, b / scale, true};
}

} // namespace lemlib::addons::motion_profile
