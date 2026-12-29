// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/mcl/api.hpp"
#include <algorithm>
#include <cmath>

namespace lemlib::addons::mcl {
struct Beam {
        float ox, oy, ux, uy;
        bool alongX;
        float normal, wall;

        Beam(const Pose& p, const Sensor& sensor, const Config& cfg) {
            const float s = std::sin((p.heading * 0.01745329252f)), c = std::cos((p.heading * 0.01745329252f));
            ox = sensor.forward * s + sensor.right * c;
            oy = sensor.forward * c - sensor.right * s;
            const float yaw = (p.heading * 0.01745329252f) + sensor.yawDeg * 0.01745329252f;
            ux = std::sin(yaw);
            uy = std::cos(yaw);
            alongX = std::abs(ux) > std::abs(uy);
            normal = alongX ? ux : uy;
            wall = alongX ? (normal > 0 ? cfg.maxX : cfg.minX) : (normal > 0 ? cfg.maxY : cfg.minY);
        }

        float range(float cx, float cy, const Config& cfg) const {
            const float x = cx + ox, y = cy + oy;
            if (x <= cfg.minX || x >= cfg.maxX || y <= cfg.minY || y >= cfg.maxY) return -1;
            const float predicted = (wall - (alongX ? x : y)) / normal;
            const float hit = alongX ? y + predicted * uy : x + predicted * ux;
            if (hit <= (alongX ? cfg.minY : cfg.minX) + cfg.cornerMargin ||
                hit >= (alongX ? cfg.maxY : cfg.maxX) - cfg.cornerMargin)
                return -1;
            return predicted;
        }
};

float Search::uniform() {
    seed = 1664525u * seed + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}

bool Search::start(Pose center, Config config, float radius) {
    cancel();
    const float w = config.maxX - config.minX, h = config.maxY - config.minY;
    if (!(radius >= 2 && radius <= 24) || !(config.maxAngleDeg > 0 && config.maxAngleDeg < 45) || !std::isfinite(w) ||
        !std::isfinite(h) || !(config.cornerMargin >= 0 && 2 * config.cornerMargin < std::min(w, h)) ||
        !(center.x > config.minX && center.x < config.maxX && center.y > config.minY && center.y < config.maxY) ||
        !std::isfinite(center.heading) || config.mask > 15 || config.periodMs < 10 || config.periodMs > 250)
        return false;
    unsigned slots = 0;
    for (unsigned i = 0; i < 4; ++i)
        if (config.mask & (1u << i)) {
            auto s = config.sensors[i];
            if (!(s.sigma > 0 && std::isfinite(s.sigma)) || !std::isfinite(s.yawDeg) || !std::isfinite(s.forward) ||
                !std::isfinite(s.right))
                return false;
            ++slots;
        }
    if (slots < 2) return false;
    cfg = config;
    previous = center;
    sampled = false;
    minX = center.x - radius;
    maxX = center.x + radius;
    minY = center.y - radius;
    maxY = center.y + radius;
    movement = rotation = 0;
    consistent = 0;
    for (int i = 0; i < count; ++i)
        cloud[i] = {minX + (i % side + uniform()) * 2 * radius / side,
                    minY + (i / side + uniform()) * 2 * radius / side};
    status.active = true;
    return true;
}

Fix Search::get(std::uint32_t now) const {
    auto f = status;
    f.ready = f.ready && now - f.sampleMs <= cfg.periodMs;
    return f;
}

Fix Search::update(std::uint32_t now, Pose p, std::array<float, 4> ranges) {
    if (!status.active) return {};
    movement += std::hypot(p.x - previous.x, p.y - previous.y);
    rotation += std::abs(std::remainder(p.heading - previous.heading, 360.f));
    previous = p;
    if (!(movement <= 0.25f && rotation <= 1.f)) {
        cancel();
        return {};
    }
    if (sampled && now - status.sampleMs < cfg.periodMs) return get(now);
    if (sampled && now - status.sampleMs > cfg.periodMs * 2) consistent = 0;
    sampled = true;
    for (unsigned i = 0; i < 4; ++i)
        if (!(cfg.mask & (1u << i)) || !(ranges[i] >= 20.f / 25.4f && ranges[i] <= 2000.f / 25.4f)) ranges[i] = 0;
    measure(p, ranges, now);
    return get(now);
}

void Search::measure(Pose prior, const std::array<float, 4>& ranges, std::uint32_t now) {
    if (!status.active) return;
    status.ready = false;
    status.sampleMs = now;
    weights.fill(1);
    unsigned axes = 0;
    for (unsigned j = 0; j < 4; ++j) {
        if (!(ranges[j] > 0)) continue;
        const auto& sensor = cfg.sensors[j];
        Beam beam(prior, sensor, cfg);
        if (std::abs(beam.normal) < std::cos(cfg.maxAngleDeg * 0.01745329252f)) continue;
        axes |= beam.alongX ? 1 : 2;
        for (int i = 0; i < count; ++i) {
            const float dist = beam.range(cloud[i].x, cloud[i].y, cfg);
            const float z = (dist - ranges[j]) / sensor.sigma;
            weights[i] *= dist > 0 ? std::exp(-0.5f * z * z) : 0;
        }
    }
    float total = 0, x = 0, y = 0;
    for (int i = 0; i < count; ++i) {
        total += weights[i];
        x += weights[i] * cloud[i].x;
        y += weights[i] * cloud[i].y;
    }
    if (axes != 3 || !(total > 0.0001f)) {
        consistent = 0;
        return;
    }
    x /= total;
    y /= total;
    float variance = 0;
    for (int i = 0; i < count; ++i) {
        const float dx = x - cloud[i].x, dy = y - cloud[i].y;
        variance += weights[i] * (dx * dx + dy * dy);
    }
    const float spread = std::sqrt(variance / total);
    const bool stable = spread <= 1.5f && std::hypot(x - status.x, y - status.y) < 0.65f;
    consistent = stable ? consistent + 1 : 0;
    status.x = x;
    status.y = y;
    status.spread = spread;
    // Do not commit a cloud pinned to the edge of the requested search region.
    status.ready = consistent >= 3 && x > minX + 1 && x < maxX - 1 && y > minY + 1 && y < maxY - 1;
    // Systematic importance resampling with bounded roughening at rest.
    const float stride = total / count, start = uniform() * stride;
    int index = 0;
    float cumulative = weights[0];
    for (int i = 0; i < count; ++i) {
        while (index + 1 < count && cumulative <= start + i * stride) cumulative += weights[++index];
        next[i] = {std::clamp(cloud[index].x + (uniform() - 0.5f) * 0.9f, minX, maxX),
                   std::clamp(cloud[index].y + (uniform() - 0.5f) * 0.9f, minY, maxY)};
    }
    cloud = next;
}
} // namespace lemlib::addons::mcl
