#pragma once
// Optional V5 adapter. Include from a user-owned .cpp after configuring your own devices.
#include "main.h"
#include "pluslib/api.hpp"
#include "autonomy.hpp"

namespace team_example {
// Encoder callback returns left and right cumulative wheel travel in inches, both positive forward.
// The caller owns cancellation and output. Do not run another chassis drive at the same time.
template <typename Encoders, typename Motors, typename Canceled> Result
run(Drive& drive, pluslib::Chassis& chassis, float trackWidth, Encoders wheels, Motors motors, Canceled canceled) {
    const auto mode = pros::competition::get_status();
    auto prev = wheels();
    auto last = pros::millis();
    Result result = Result::Invalid;
    if (!(trackWidth > 0 && std::isfinite(trackWidth))) {
        motors(0, 0);
        return result;
    }
    do {
        const auto p = chassis.getPose();
        const auto q = pluslib::getWallStats();
        const auto w = wheels();
        const auto now = pros::millis();
        const float dt = (now - last) * .001f;
        const bool active = !(mode & COMPETITION_DISABLED) && mode == pros::competition::get_status();
        const auto cmd = drive.step(now,
                                    {{p.x, p.y, p.theta},
                                     (w.first + w.second) / 2,
                                     (w.first - w.second) * 57.29578f / trackWidth,
                                     dt > 0 ? (w.first - prev.first) / dt : 0,
                                     dt > 0 ? (w.second - prev.second) / dt : 0,
                                     q.sigmaX,
                                     q.sigmaY,
                                     q.sigmaHeading,
                                     static_cast<std::uint8_t>(q.enabled ? q.activeMask : 0)},
                                    active, canceled());
        result = cmd.result;
        if (result != Result::Running) break;
        if (mode != pros::competition::get_status()) {
            result = Result::ModeChanged;
            break;
        }
        motors(cmd.left, cmd.right);
        last = now;
        prev = w;
        pros::delay(10);
    } while (true);
    motors(0, 0);
    return result;
}

// For two known clear, perpendicular wall beams. Pause normal EKF ranging before using this
// helper to avoid changing the prior mid-search. Restore the caller's desired mode afterwards.
inline mc::Fix observeCorner(mc::Search& search, pluslib::Chassis& chassis, std::uint8_t front, std::uint8_t right) {
    auto inches = [](std::uint8_t port) {
        const auto mm = pros::c::distance_get(port);
        if (mm < 30 || mm > 2000) return 0.f;
        if (mm > 200) {
            const int quality = pros::c::distance_get_confidence(port);
            if (quality < 10 || quality > 63) return 0.f;
        }
        return mm / 25.4f;
    };
    const auto p = chassis.getPose();
    return search.update(pros::millis(), {p.x, p.y, p.theta}, {inches(front), inches(right), 0, 0});
}
} // namespace team_example
